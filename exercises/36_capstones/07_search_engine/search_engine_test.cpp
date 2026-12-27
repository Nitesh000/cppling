#include "search_engine.hpp"

#include <algorithm>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <vector>

#include "stages.hpp"

namespace {

std::string words(const std::string& text) {
    std::string out;
    for (const auto& t : tokenize(text)) {
        if (t.end <= t.begin || t.end > text.size()) return "(wrong positions for " + t.word + ")";
        out += t.word + "@" + std::to_string(t.begin) + " ";
    }
    return out;
}

// The ids in the order of the results, or "error" for a QueryError.
std::string ranked(const SearchEngine& e, const std::string& query, std::size_t limit = 10) {
    try {
        std::string out;
        for (const auto& hit : e.search(query, limit)) out += (out.empty() ? "" : " ") + std::to_string(hit.doc);
        return out;
    } catch (const QueryError&) {
        return "error";
    }
}

// The ids in ascending order, for tests that aren't about the ranking.
std::string found(const SearchEngine& e, const std::string& query) {
    try {
        std::vector<DocId> ids;
        for (const auto& hit : e.search(query, 1000)) ids.push_back(hit.doc);
        std::ranges::sort(ids);
        std::string out;
        for (auto id : ids) out += (out.empty() ? "" : " ") + std::to_string(id);
        return out;
    } catch (const QueryError&) {
        return "error";
    }
}

SearchEngine animals() {
    SearchEngine e;
    e.add("The cat sat on the mat.");           // 0
    e.add("A dog chased the cat!");             // 1
    e.add("Dog and bird are friends");          // 2
    e.add("New York is a big city");            // 3
    e.add("York has a new big cat");            // 4
    return e;
}

std::string bytes(const std::string& data) {
    std::string out;
    for (unsigned char c : data) out += std::to_string(c) + " ";
    return out;
}

}  // namespace

STAGE(1, "text becomes words") {
    CHECK(words("") == "");
    CHECK(words("Hello, World!") == "hello@0 world@7 ");
    CHECK(words("  C++23 is-fun\n(really) ") == "c@2 23@5 is@8 fun@11 really@16 ");
    CHECK(words("...") == "");
    CHECK_MESSAGE(words("Gr\xc3\xbc\xc3\x9f""e x") == "gr\xc3\xbc\xc3\x9f""e@0 x@8 ", "bytes from 0x80 up belong to the word");
}

STAGE(2, "finding documents with a word") {
    SearchEngine e;
    CHECK(e.add("The cat sat. The cat ran.") == 0);
    CHECK(e.add("A dog") == 1);
    CHECK(e.add("CAT and dog") == 2);
    CHECK(found(e, "cat") == "0 2");
    CHECK(found(e, "Dog") == "1 2");
    CHECK(found(e, "ca") == "");
    CHECK(found(SearchEngine(), "cat") == "");
}

STAGE(2, "removing documents") {
    auto e = animals();
    CHECK(e.remove(1));
    CHECK_FALSE(e.remove(1));
    CHECK_FALSE(e.remove(99));
    CHECK(found(e, "cat") == "0 4");
    CHECK(found(e, "chased") == "");
    CHECK_MESSAGE(e.add("new cat") == 5, "the id 1 isn't used again");
    CHECK(found(e, "cat") == "0 4 5");
}

STAGE(3, "combining words") {
    const auto e = animals();
    CHECK(found(e, "cat dog") == "1");
    CHECK(found(e, "cat OR dog") == "0 1 2 4");
    CHECK(found(e, "cat -dog") == "0 4");
    CHECK(found(e, "-dog cat") == "0 4");
    CHECK(found(e, "-cat") == "2 3");
    CHECK_MESSAGE(found(e, "bird OR cat dog") == "1 2", "bird OR (cat dog)");
    CHECK(found(e, "(bird OR cat) dog") == "1 2");
    CHECK(found(e, "(mat OR city) (cat OR york)") == "0 3");
    CHECK(found(e, "-(cat OR dog)") == "3");
    CHECK(found(e, "cat -(the OR dog)") == "4");
    CHECK(found(e, "--cat") == "0 1 4");
    CHECK(found(e, "(((cat)))(dog)") == "1");
    CHECK_MESSAGE(found(e, "cat or dog") == "", "a small \"or\" is a normal word, and no document has it");
    CHECK(found(e, "ORbird") == "");
    CHECK(found(e, "cat +++") == "");
}

STAGE(3, "mistakes in queries") {
    const auto e = animals();
    for (const std::string query : {"", "  ", "(", ")", "()", "(cat", "cat)", "OR", "cat OR", "OR cat", "cat OR OR dog", "cat (OR dog)", "-", "cat - dog", "-)", "\"new york"}) {
        CAPTURE(query);
        CHECK(found(e, query) == "error");
    }
    CHECK(found(e, std::string(100'000, '(')) == "error");
    CHECK_MESSAGE(found(e, std::string(100'000, '-') + "cat") == "error", "100 000 operators inside each other. Is there a limit?");
}

STAGE(4, "phrases") {
    auto e = animals();
    CHECK(found(e, "new york") == "3 4");
    CHECK(found(e, "\"new york\"") == "3");
    CHECK(found(e, "\"New, York\"") == "3");
    CHECK(found(e, "\"york new\"") == "");
    CHECK(found(e, "\"new big cat\"") == "4");
    CHECK(found(e, "big -\"new york\"") == "4");
    CHECK(found(e, "\"cat\"") == "0 1 4");
    CHECK(found(e, "\"\"") == "");
    CHECK_MESSAGE(found(e, "new-york") == "3", "a term that contains several words is a phrase");
    e.add("a a a b a b c");  // 5
    CHECK_MESSAGE(found(e, "\"a b c\"") == "5", "the first a b isn't followed by c, but the second is");
    CHECK(found(e, "\"b a b a\"") == "");
}

STAGE(5, "the score is BM25") {
    SearchEngine e;
    e.add("cat dog");
    e.add("cat cat bird fish");
    e.add("bird");
    const auto hits = e.search("cat");
    REQUIRE(hits.size() == 2);
    // N = 3, df = 2, average length 7/3
    CHECK_MESSAGE(hits[0].doc == 1, "it has the word twice");
    CHECK(hits[0].score == doctest::Approx(0.538).epsilon(0.003));
    CHECK(hits[1].score == doctest::Approx(0.499).epsilon(0.003));
    CHECK(e.search("-cat").at(0).score == 0);
}

STAGE(5, "the best results come first") {
    SearchEngine e;
    e.add("the river and the boat and the sea");       // 0
    e.add("the the the the the the the the the the");  // 1
    e.add("the boat");                                 // 2
    e.add("a boat that belongs to a man who lives in a house near the river with his dog");  // 3
    e.add("the end");                                  // 4
    CHECK_MESSAGE(ranked(e, "boat") == "2 0 3", "all have it once, so the shortest text wins");
    CHECK_MESSAGE(ranked(e, "the OR sea").starts_with("0"), "sea is rare, so it says much more than \"the\"");
    CHECK(ranked(e, "boat", 2) == "2 0");
    CHECK(ranked(e, "boat", 0) == "");
    CHECK_MESSAGE(ranked(e, "boat -dog") == ranked(e, "(boat boat) -dog"), "repeating a word changes nothing");
    const auto once = e.search("boat"), twice = e.search("boat boat");
    REQUIRE(twice.size() == once.size());
    CHECK(twice.at(0).score == doctest::Approx(once.at(0).score));
    CHECK_MESSAGE(e.search("boat -(sea river)").at(0).score == doctest::Approx(once.at(0).score), "words behind a minus don't count");
    e.add("the boat");  // 5, the same as 2
    CHECK_MESSAGE(ranked(e, "boat", 2) == "2 5", "equal scores: the smaller id first");
}

STAGE(6, "prefixes") {
    SearchEngine e;
    e.add("computer science");
    e.add("a company of computers");
    e.add("come here");
    CHECK(found(e, "comp*") == "0 1");
    CHECK(found(e, "com*") == "0 1 2");
    CHECK(found(e, "computer*") == "0 1");
    CHECK(found(e, "COMPUTERS*") == "1");
    CHECK(found(e, "x*") == "");
    CHECK(found(e, "com* -comp*") == "2");
    CHECK_MESSAGE(ranked(e, "comp*") == "1 0", "document 1 has two different words that match");
    CHECK(found(e, "*") == "");
}

STAGE(6, "suggestions for typing mistakes") {
    SearchEngine e;
    e.add("house mouse horse");
    e.add("mouse trap");
    e.add("elephant");
    auto suggest = [&e](const std::string& word) {
        std::string out;
        for (const auto& s : e.suggest(word)) out += s + " ";
        return out;
    };
    CHECK_MESSAGE(suggest("mouse") == "", "this word is fine");
    CHECK(suggest("elefant") == "elephant ");
    CHECK_MESSAGE(suggest("mose") == "mouse horse house ", "mouse needs one change, the others two");
    CHECK_MESSAGE(suggest("rouse") == "mouse house horse ", "house and mouse need one change each, but mouse is in more documents");
    CHECK(suggest("xyz") == "");
    CHECK(suggest("tr") == "trap ");
}

STAGE(7, "snippets show the best place") {
    SearchEngine e;
    const auto id = e.add("One day the Cat, the old cat, met a dog. They were friends -- cat and dog -- for ever.");
    CHECK(e.snippet(id, "dog", 5) == "... old cat, met a [dog] ...");
    CHECK_MESSAGE(e.snippet(id, "cat dog", 4) == "... [cat], met a [dog] ...", "the first four words with both");
    CHECK(e.snippet(id, "one", 3) == "[One] day the ...");
    CHECK(e.snippet(id, "ever", 2) == "... for [ever]");
    CHECK(e.snippet(id, "nothing", 2) == "One day ...");
    CHECK_MESSAGE(e.snippet(id, "day -cat", 4) == "One [day] the Cat ...", "words behind a minus aren't marked");
    CHECK(e.snippet(id, "fri*", 1) == "... [friends] ...");
    const auto small = e.add("(Just two)");
    CHECK(e.snippet(small, "two") == "Just [two]");
    CHECK(e.snippet(e.add("..."), "two") == "");
}

STAGE(8, "lists of numbers become small") {
    CHECK(bytes(encode_postings({})) == "0 ");
    CHECK(bytes(encode_postings({{5, {0, 3}}, {305, {200}}})) == "2 5 2 0 3 172 2 1 200 1 ");
    std::vector<Posting> many;
    for (std::uint32_t i = 0; i < 1000; ++i) many.push_back({1'000'000 + i * 3, {i, i + 1, i + 100}});
    many.push_back({UINT32_MAX, {UINT32_MAX}});
    const auto data = encode_postings(many);
    CHECK_MESSAGE(data.size() < 7000, "16 KB of numbers should fit in 7 KB, but this has " << data.size() << " bytes");
    CHECK((decode_postings(data) == many));
}

STAGE(8, "damaged lists are noticed") {
    const auto good = encode_postings({{5, {0, 3}}, {305, {200}}});
    for (std::size_t n = 0; n < good.size(); ++n) CHECK_THROWS_AS(decode_postings(good.substr(0, n)), std::runtime_error);
    CHECK_THROWS_AS(decode_postings(good + "x"), std::runtime_error);
    CHECK_THROWS_AS(decode_postings("\xff\xff\xff\xff\x0f"), std::runtime_error);      // four billion postings
    CHECK_THROWS_AS(decode_postings("\xff\xff\xff\xff\xff\xff\xff"), std::runtime_error);  // a number without end
    CHECK_THROWS_AS(decode_postings("\x01\xff\xff\xff\xff\x7f\x01\x01"), std::runtime_error);  // more than 32 bits
}

STAGE(8, "saving and loading") {
    auto e = animals();
    e.remove(4);
    const auto data = e.save();
    auto copy = SearchEngine::load(data);
    for (const std::string query : {"cat", "big OR the", "\"new york\"", "-cat", "c*"}) {
        CAPTURE(query);
        CHECK(ranked(copy, query) == ranked(e, query));
    }
    REQUIRE(copy.search("cat").size() == 2);
    CHECK(copy.search("cat").at(0).score == doctest::Approx(e.search("cat").at(0).score));
    CHECK(copy.snippet(3, "york") == e.snippet(3, "york"));
    CHECK_MESSAGE(copy.add("one more cat") == 5, "the id 4 was used before saving");
    CHECK(copy.remove(0));
    CHECK(found(copy, "cat") == "1 5");
    CHECK(found(SearchEngine::load(SearchEngine().save()), "x") == "");

    CHECK_THROWS_AS(SearchEngine::load(""), std::runtime_error);
    for (std::size_t n = 0; n < data.size(); ++n) CHECK_THROWS_AS(SearchEngine::load(data.substr(0, n)), std::runtime_error);
    for (std::size_t n = 0; n < data.size(); ++n)
        for (int change : {1, 128, 255}) {
            auto bad = data;
            bad[n] = static_cast<char>(bad[n] ^ change);
            try {
                const auto engine = SearchEngine::load(bad);
                CHECK(engine.search("cat OR new").size() <= 10);  // some changes only touch the texts
            } catch (const std::runtime_error&) {
            }
        }
}
