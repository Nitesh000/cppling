// search_engine: Capstone: a search engine
//
// How does a search in millions of documents take milliseconds? Nobody reads
// the documents when you search. They were read before, and turned into an INVERTED
// INDEX, like the one at the end of a book:
//
//     document 0: "the cat sat"         cat -> 0 (position 1), 2 (position 0)
//     document 2: "cat and dog"         dog -> 2 (position 2)
//                                       sat -> 0 (position 2)
//
// "cat dog" then means: take two sorted lists and keep what is in both. Lucene
// (inside Elasticsearch), and the full-text search of PostgreSQL and SQLite
// work like this.
//
// The order of the results matters as much as finding them. BM25 is the
// formula nearly everybody starts with. A document gets a higher score if it
// contains the word often (tf), if few documents contain the word (df), and if
// it is short. For each word of the query, add up:
//
//     idf = ln(1 + (N - df + 0.5) / (df + 0.5))
//     idf * tf * (k + 1) / (tf + k * (1 - b + b * length / average_length))
//
// with N documents, lengths counted in words, k = 1.2 and b = 0.75.
//
// YOUR TASK, in stages:
//
//   1. tokenize: a word is a run of ASCII letters, digits and bytes from 0x80
//      up (parts of UTF-8 characters). Capital ASCII letters become small.
//   2. add, remove and search for a single word.
//   3. The query language:   cat dog      both words
//                            cat OR dog   one of them; binds less than "both"
//                            cat -dog     cat without dog
//                            (a OR b) c   parentheses
//      OR is only an operator in capitals. A "-" in the middle of a word
//      is none: well-known means the phrase "well known". A term without any
//      letter or digit matches nothing. Throw QueryError if something is missing: an
//      empty query, an open parenthesis or quote, OR without a side, a lonely "-".
//   4. Phrases: "new york" matches these words right behind each other.
//   5. Scores with BM25. All words of the query count, once each, also those in
//      phrases, but not what stands behind a "-". Best first; equal: smaller id first.
//   6. Prefixes: comp* finds all words that start with comp. Every one of
//      them counts for the score. And suggest, for typing mistakes.
//   7. snippet: the best place in the text, with the hits marked.
//   8. Compression: neighbours in a sorted list are close, so store the gaps, and
//      small numbers in few bytes. Then save and load. Damaged data must give
//      a std::runtime_error, never a crash.
//
// Check it:  ./cppling check search_engine
// Stuck?     ./cppling hint search_engine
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
    // TODO
    return {};
}

// Format: the number of postings, then for each: the gap to the document before
// (the first one: its id), the number of positions, and the positions as gaps in the same
// way. Every number is a varint: 7 bits per byte, the lowest first, and the
// highest bit of a byte is set if more bytes follow. 300 is 0xAC 0x02.
inline std::string encode_postings(const std::vector<Posting>& postings) {
    // TODO
    return "";
}

inline std::vector<Posting> decode_postings(std::string_view data) {
    // TODO
    return {};
}

class SearchEngine {
public:
    // Ids are 0, 1, 2... and are never used again.
    DocId add(std::string text) {
        // TODO
        return 0;
    }

    // False if there is no such document.
    bool remove(DocId id) {
        // TODO
        return false;
    }

    std::vector<Hit> search(std::string_view query, std::size_t limit = 10) const {
        // TODO
        return {};
    }

    // For a word that isn't in the index: up to 3 words that are, at most 2 changes
    // away (one letter more, less or different is one change). Fewer changes first, then
    // words in more documents, then the alphabet. Nothing if the word is in the index.
    std::vector<std::string> suggest(const std::string& word) const {
        // TODO
        return {};
    }

    // At most `width` neighbouring words of the document, from the first place with
    // the most different words of the query. Hits are in brackets, and "..."
    // shows that something is missing: "... the [cat] sat on ...". The text between
    // the words stays as it is. No hit at all: the beginning of the document.
    std::string snippet(DocId id, std::string_view query, std::size_t width = 8) const {
        // TODO
        return "";
    }

    // Everything in one text, for a file. The engine that load returns behaves
    // exactly like this one, also when more documents are added.
    std::string save() const {
        // TODO
        return "";
    }

    static SearchEngine load(std::string_view data) {
        // TODO
        return {};
    }

private:
    // TODO: the index and the documents
};
