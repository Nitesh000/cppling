// search_engine: solution
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <functional>
#include <map>
#include <set>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

using DocId = std::uint32_t;

struct Token {
    std::string word;       // in small letters
    std::size_t begin = 0;  // where it is in the text: from begin to end - 1
    std::size_t end = 0;
};

struct Posting {
    DocId doc = 0;
    std::vector<std::uint32_t> positions;  // the first word of a document has position 0
    bool operator==(const Posting&) const = default;
};

struct Hit {
    DocId doc = 0;
    double score = 0;
};

struct QueryError : std::runtime_error {
    using std::runtime_error::runtime_error;
};

inline std::vector<Token> tokenize(std::string_view text) {
    // Good enough for many languages, but not for all: Chinese has no spaces,
    // and "é" can be written in two ways. The library ICU knows these rules.
    // Real engines also reduce words to their stem: "running" -> "run".
    auto part_of_word = [](char c) {
        const auto u = static_cast<unsigned char>(c);
        return (u >= '0' && u <= '9') || (u >= 'a' && u <= 'z') || (u >= 'A' && u <= 'Z') || u >= 0x80;
    };
    std::vector<Token> out;
    std::size_t i = 0;
    while (i < text.size()) {
        if (!part_of_word(text[i])) {
            ++i;
            continue;
        }
        Token t{"", i, i};
        for (; i < text.size() && part_of_word(text[i]); ++i) t.word += text[i] >= 'A' && text[i] <= 'Z' ? static_cast<char>(text[i] - 'A' + 'a') : text[i];
        t.end = i;
        out.push_back(std::move(t));
    }
    return out;
}

// 7 bits per byte; the highest bit says "more to come". So 0 to 127 need one byte.
inline void put_varint(std::string& out, std::uint32_t n) {
    for (; n >= 0x80; n >>= 7) out += static_cast<char>(static_cast<unsigned char>(n | 0x80));
    out += static_cast<char>(n);
}

// Takes numbers and texts from the front, and checks everything.
class Reader {
public:
    explicit Reader(std::string_view data) : data_(data) {}
    std::uint32_t number() {
        std::uint64_t n = 0;
        for (int shift = 0; shift < 35; shift += 7) {
            if (data_.empty()) throw std::runtime_error("the data ends too early");
            const auto byte = static_cast<unsigned char>(data_.front());
            data_.remove_prefix(1);
            n |= static_cast<std::uint64_t>(byte & 0x7F) << shift;
            if (byte < 0x80) {
                if (n > UINT32_MAX) break;
                return static_cast<std::uint32_t>(n);
            }
        }
        throw std::runtime_error("a number is too large");
    }
    // A number of things that follow. Each needs at least one byte. Without
    // this check, five damaged bytes could ask for gigabytes of memory.
    std::uint32_t count() {
        const auto n = number();
        if (n > data_.size()) throw std::runtime_error("a count is too large");
        return n;
    }
    std::string text() {
        const auto n = count();
        std::string out(data_.substr(0, n));
        data_.remove_prefix(n);
        return out;
    }
    bool empty() const { return data_.empty(); }

private:
    std::string_view data_;
};

inline std::uint32_t add_gap(std::uint32_t last, std::uint32_t gap) {
    if (gap > UINT32_MAX - last) throw std::runtime_error("a number is too large");
    return last + gap;
}

// Format: the number of postings, then for each: the gap to the document before
// (the first one: its id), the number of positions, and the positions as gaps in the same
// way. Every number is a varint: 7 bits per byte, the lowest first, and the
// highest bit of a byte is set if more bytes follow. 300 is 0xAC 0x02.
inline std::string encode_postings(const std::vector<Posting>& postings) {
    std::string out;
    put_varint(out, static_cast<std::uint32_t>(postings.size()));
    DocId last_doc = 0;
    for (const auto& p : postings) {
        put_varint(out, p.doc - last_doc);
        last_doc = p.doc;
        put_varint(out, static_cast<std::uint32_t>(p.positions.size()));
        std::uint32_t last = 0;
        for (auto position : p.positions) {
            put_varint(out, position - last);
            last = position;
        }
    }
    return out;
}

inline std::vector<Posting> decode_postings(std::string_view data) {
    Reader in(data);
    std::vector<Posting> out(in.count());
    DocId doc = 0;
    for (auto& p : out) {
        p.doc = doc = add_gap(doc, in.number());
        p.positions.resize(in.count());
        std::uint32_t last = 0;
        for (auto& position : p.positions) position = last = add_gap(last, in.number());
    }
    if (!in.empty()) throw std::runtime_error("unexpected data after the postings");
    return out;
}

class SearchEngine {
public:
    // Ids are 0, 1, 2... and are never used again.
    DocId add(std::string text) {
        const DocId id = next_id_++;
        insert(id, std::move(text));
        return id;
    }

    // False if there is no such document.
    bool remove(DocId id) {
        const auto doc = docs_.find(id);
        if (doc == docs_.end()) return false;
        // Large engines only note the id as deleted, and clean up when they
        // rewrite a part of the index. Here the lists are changed at once.
        for (const auto& token : tokenize(doc->second.text)) {
            const auto it = index_.find(token.word);
            if (it == index_.end()) continue;  // a repeated word, already done
            std::erase_if(it->second, [id](const Posting& p) { return p.doc == id; });
            if (it->second.empty()) index_.erase(it);
        }
        total_length_ -= doc->second.length;
        docs_.erase(doc);
        return true;
    }

    std::vector<Hit> search(std::string_view query, std::size_t limit = 10) const {
        Query q(*this, query);
        std::vector<Hit> hits;
        for (DocId doc : q.docs) hits.push_back({doc, 0});
        for (const auto& word : q.words) add_scores(word, hits);
        const auto better = [](const Hit& a, const Hit& b) { return a.score != b.score ? a.score > b.score : a.doc < b.doc; };
        // Only the best ones are needed in order, not all of them.
        const auto end = hits.begin() + static_cast<std::ptrdiff_t>(std::min(limit, hits.size()));
        std::partial_sort(hits.begin(), end, hits.end(), better);
        hits.erase(end, hits.end());
        return hits;
    }

    // For a word that isn't in the index: up to 3 words that are, at most 2 changes
    // away (one letter more, less or different is one change). Fewer changes first, then
    // words in more documents, then the alphabet. Nothing if the word is in the index.
    std::vector<std::string> suggest(const std::string& word) const {
        if (index_.contains(word)) return {};
        struct Candidate {
            int distance;
            std::size_t docs;
            std::string word;
        };
        std::vector<Candidate> found;
        // Looks at every word: fine for 100 000 of them. Larger engines walk
        // through the sorted words together with an automaton that knows which
        // beginnings can still lead to a match.
        for (const auto& [other, postings] : index_) {
            const auto difference = other.size() > word.size() ? other.size() - word.size() : word.size() - other.size();
            if (difference > 2) continue;
            if (const int d = distance(word, other); d <= 2) found.push_back({d, postings.size(), other});
        }
        std::ranges::sort(found, [](const Candidate& a, const Candidate& b) {
            if (a.distance != b.distance) return a.distance < b.distance;
            if (a.docs != b.docs) return a.docs > b.docs;
            return a.word < b.word;
        });
        std::vector<std::string> out;
        for (std::size_t i = 0; i < found.size() && i < 3; ++i) out.push_back(found[i].word);
        return out;
    }

    // At most `width` neighbouring words of the document, from the first place with
    // the most different words of the query. Hits are in brackets, and "..."
    // shows that something is missing: "... the [cat] sat on ...". The text between
    // the words stays as it is. No hit at all: the beginning of the document.
    std::string snippet(DocId id, std::string_view query, std::size_t width = 8) const {
        const std::string& text = docs_.at(id).text;
        const auto tokens = tokenize(text);
        if (tokens.empty()) return "";
        const auto wanted = Query(*this, query).words;
        width = std::min(std::max<std::size_t>(width, 1), tokens.size());

        // A window slides over the document. Only two words change per step.
        std::map<std::string, int> inside;
        std::size_t best = 0, best_count = 0;
        for (std::size_t i = 0; i < tokens.size(); ++i) {
            if (wanted.contains(tokens[i].word)) ++inside[tokens[i].word];
            if (i >= width)
                if (auto it = inside.find(tokens[i - width].word); it != inside.end() && --it->second == 0) inside.erase(it);
            if (i + 1 >= width && inside.size() > best_count) {
                best_count = inside.size();
                best = i + 1 - width;
            }
        }

        std::string out = best > 0 ? "... " : "";
        for (std::size_t i = best; i < best + width; ++i) {
            const auto& t = tokens[i];
            if (i > best) out += text.substr(tokens[i - 1].end, t.begin - tokens[i - 1].end);
            const std::string original = text.substr(t.begin, t.end - t.begin);
            out += wanted.contains(t.word) ? "[" + original + "]" : original;
        }
        return out + (best + width < tokens.size() ? " ..." : "");
    }

    // Everything in one text, for a file. The engine that load returns behaves
    // exactly like this one, also when more documents are added.
    std::string save() const {
        std::string out(magic);
        put_varint(out, next_id_);
        put_varint(out, static_cast<std::uint32_t>(docs_.size()));
        for (const auto& [id, doc] : docs_) {
            put_varint(out, id);
            put_text(out, doc.text);
        }
        put_varint(out, static_cast<std::uint32_t>(index_.size()));
        for (const auto& [word, postings] : index_) {
            put_text(out, word);
            put_text(out, encode_postings(postings));
        }
        return out;
        // Lucene writes files that can be used without reading them completely:
        // mapped into memory, with the lists cut into blocks and a small
        // table to jump into the middle of a list.
    }

    static SearchEngine load(std::string_view data) {
        if (!data.starts_with(magic)) throw std::runtime_error("this isn't a saved search engine");
        Reader in(data.substr(magic.size()));
        SearchEngine engine;
        engine.next_id_ = in.number();
        for (auto n = in.count(); n > 0; --n) {
            const DocId id = in.number();
            if (id >= engine.next_id_) throw std::runtime_error("bad document id");
            std::string text = in.text();
            const auto length = tokenize(text).size();
            if (!engine.docs_.emplace(id, Doc{std::move(text), length}).second) throw std::runtime_error("a document appears twice");
            engine.total_length_ += length;
        }
        for (auto n = in.count(); n > 0; --n) {
            const std::string word = in.text();
            auto postings = decode_postings(in.text());
            // The rest of the class trusts the index, so check it here once.
            if (postings.empty()) throw std::runtime_error("a word without documents");
            for (std::size_t i = 0; i < postings.size(); ++i)
                if (!engine.docs_.contains(postings[i].doc) || (i > 0 && postings[i].doc <= postings[i - 1].doc)) throw std::runtime_error("bad postings");
            if (!engine.index_.emplace(word, std::move(postings)).second) throw std::runtime_error("a word appears twice");
        }
        if (!in.empty()) throw std::runtime_error("unexpected data at the end");
        return engine;
    }

private:
    static constexpr std::string_view magic = "CPSE1";
    using Docs = std::vector<DocId>;  // always sorted

    struct Doc {
        std::string text;
        std::size_t length = 0;  // in words
    };
    std::map<DocId, Doc> docs_;
    // Sorted, because a prefix search needs all words with one beginning, and
    // in a sorted map they are neighbours. The lists are sorted by document.
    std::map<std::string, std::vector<Posting>, std::less<>> index_;
    std::size_t total_length_ = 0;
    DocId next_id_ = 0;

    static void put_text(std::string& out, const std::string& text) {
        put_varint(out, static_cast<std::uint32_t>(text.size()));
        out += text;
    }

    void insert(DocId id, std::string text) {
        const auto tokens = tokenize(text);
        for (std::size_t i = 0; i < tokens.size(); ++i) {
            auto& postings = index_[tokens[i].word];
            if (postings.empty() || postings.back().doc != id) postings.push_back({id, {}});  // ids only grow, so it stays sorted
            postings.back().positions.push_back(static_cast<std::uint32_t>(i));
        }
        total_length_ += tokens.size();
        docs_[id] = {std::move(text), tokens.size()};
    }

    const std::vector<Posting>& postings(const std::string& word) const {
        static const std::vector<Posting> none;
        const auto it = index_.find(word);
        return it == index_.end() ? none : it->second;
    }

    static const Posting* posting_of(const std::vector<Posting>& list, DocId doc) {
        const auto it = std::ranges::lower_bound(list, doc, {}, &Posting::doc);
        return it != list.end() && it->doc == doc ? &*it : nullptr;
    }

    void add_scores(const std::string& word, std::vector<Hit>& hits) const {
        constexpr double k = 1.2, b = 0.75;
        const auto& list = postings(word);
        const auto n = static_cast<double>(docs_.size()), df = static_cast<double>(list.size());
        const double idf = std::log(1 + (n - df + 0.5) / (df + 0.5));
        const double average = static_cast<double>(total_length_) / n;
        for (auto& hit : hits)
            if (const Posting* p = posting_of(list, hit.doc)) {
                const auto tf = static_cast<double>(p->positions.size());
                const auto length = static_cast<double>(docs_.at(hit.doc).length);
                hit.score += idf * tf * (k + 1) / (tf + k * (1 - b + b * length / average));
            }
    }

    static int distance(const std::string& a, const std::string& b) {
        // The classic table, but only its last row is kept.
        std::vector<int> row(b.size() + 1);
        for (std::size_t j = 0; j <= b.size(); ++j) row[j] = static_cast<int>(j);
        for (std::size_t i = 1; i <= a.size(); ++i) {
            int diagonal = std::exchange(row[0], static_cast<int>(i));
            for (std::size_t j = 1; j <= b.size(); ++j) {
                const int changed = diagonal + (a[i - 1] != b[j - 1]);
                diagonal = row[j];
                row[j] = std::min({changed, row[j] + 1, row[j - 1] + 1});
            }
        }
        return row[b.size()];
    }

    // Parses a query and evaluates it on the way. An engine that wants to start with
    // the rarest word, or to show the query, would build a tree first.
    struct Query {
        const SearchEngine& engine;
        std::string_view text;
        std::size_t pos = 0;
        int minus = 0;                // inside how many "-" are we?
        int depth = 0;
        std::set<std::string> words;  // what counts for the score
        Docs docs;                    // the result

        Query(const SearchEngine& e, std::string_view t) : engine(e), text(t) {
            docs = any();
            if (!at_end()) throw QueryError("unexpected ')'");
        }

        bool at_end() {
            while (pos < text.size() && (text[pos] == ' ' || text[pos] == '\t' || text[pos] == '\n')) ++pos;
            return pos >= text.size();
        }
        static bool ends_term(char c) { return c == ' ' || c == '\t' || c == '\n' || c == '(' || c == ')' || c == '"'; }
        bool at_or() { return !at_end() && text.substr(pos).starts_with("OR") && (pos + 2 == text.size() || ends_term(text[pos + 2])); }

        Docs any() {
            Docs out = all();
            while (at_or()) {
                pos += 2;
                const Docs right = all();
                Docs both;
                std::ranges::set_union(out, right, std::back_inserter(both));
                out = std::move(both);
            }
            return out;
        }

        Docs all() {
            Docs out = single();
            while (!at_end() && text[pos] != ')' && !at_or()) {
                const Docs right = single();
                Docs both;
                std::ranges::set_intersection(out, right, std::back_inserter(both));
                out = std::move(both);
            }
            return out;
        }

        Docs single() {
            if (at_end() || text[pos] == ')' || at_or()) throw QueryError("a word is missing");
            if (depth > 100) throw QueryError("too deeply nested");
            if (text[pos] == '-') {
                ++pos;
                if (pos == text.size() || text[pos] == ' ') throw QueryError("a word is missing after '-'");
                ++minus;
                ++depth;
                const Docs without = single();
                --depth;
                --minus;
                Docs out;
                for (const auto& [id, doc] : engine.docs_)
                    if (!std::ranges::binary_search(without, id)) out.push_back(id);
                return out;
            }
            if (text[pos] == '(') {
                ++pos;
                ++depth;
                Docs out = any();
                --depth;
                if (at_end()) throw QueryError("')' is missing");
                ++pos;
                return out;
            }
            if (text[pos] == '"') {
                const auto end = text.find('"', pos + 1);
                if (end == std::string_view::npos) throw QueryError("the closing quote is missing");
                const auto inside = text.substr(pos + 1, end - pos - 1);
                pos = end + 1;
                return phrase(tokenize(inside));
            }
            const std::size_t start = pos;
            while (pos < text.size() && !ends_term(text[pos])) ++pos;
            const auto term = text.substr(start, pos - start);
            const auto tokens = tokenize(term);
            if (tokens.size() == 1 && term.ends_with('*')) return prefix(tokens[0].word);
            return phrase(tokens);
        }

        void count(const std::string& word) {
            if (minus == 0) words.insert(word);
        }

        Docs prefix(const std::string& start) {
            std::set<DocId> found;
            for (auto it = engine.index_.lower_bound(start); it != engine.index_.end() && it->first.starts_with(start); ++it) {
                count(it->first);
                for (const auto& p : it->second) found.insert(p.doc);
            }
            return {found.begin(), found.end()};
        }

        // A single word is a phrase of length one.
        Docs phrase(const std::vector<Token>& tokens) {
            if (tokens.empty()) return {};
            for (const auto& t : tokens) count(t.word);
            Docs out;
            for (const auto& first : engine.postings(tokens[0].word)) {
                const bool match = std::ranges::any_of(first.positions, [&](std::uint32_t at) {
                    for (std::size_t i = 1; i < tokens.size(); ++i) {
                        const Posting* p = posting_of(engine.postings(tokens[i].word), first.doc);
                        if (!p || !std::ranges::binary_search(p->positions, at + static_cast<std::uint32_t>(i))) return false;
                    }
                    return true;
                });
                if (match) out.push_back(first.doc);
            }
            return out;
        }
    };
};
