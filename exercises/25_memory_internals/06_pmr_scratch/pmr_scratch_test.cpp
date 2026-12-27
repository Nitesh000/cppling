#include "pmr_scratch.hpp"

#include <doctest/doctest.h>

#include <cstddef>
#include <string>

#include "counting_new.hpp"

namespace {
// Words that are too long for the small buffer inside a std::string.
std::string request(int words, int different) {
    std::string text;
    for (int i = 0; i < words; ++i) text += "A-Rather-Long-Word-Number-" + std::to_string(100 + i % different) + "\n";
    return text;
}
}  // namespace

TEST_CASE("distinct_words counts without looking at the case") {
    CHECK(distinct_words("") == 0);
    CHECK(distinct_words("  \n ") == 0);
    CHECK(distinct_words("Sea sea SEA") == 1);
    CHECK(distinct_words("she sells sea shells\nshe sells") == 4);
    CHECK(distinct_words(request(30, 7)) == 7);
}

TEST_CASE("top_word finds the most frequent word") {
    CHECK(top_word("") == "");
    CHECK(top_word("one") == "one");
    CHECK(top_word("b a B c") == "b");
    CHECK_MESSAGE(top_word("pear fig Pear FIG plum") == "fig", "both occur twice, fig comes first in the alphabet");
    CHECK(top_word(request(8, 7)) == "a-rather-long-word-number-100");
}

TEST_CASE("texts that don't fit in the buffer still work") {
    CHECK(distinct_words(request(5000, 900)) == 900);
    CHECK(top_word(request(5000, 4999)) == "a-rather-long-word-number-100");
}

TEST_CASE("distinct_words stays away from the heap") {
    const std::string text = request(35, 35);
    std::size_t n = 0;
    const auto use = heap_use_of([&] { n = distinct_words(text); });
    CHECK(n == 35);
    CHECK_MESSAGE(use.allocations == 0, "distinct_words used the heap " << use.allocations << " times (" << use.bytes << " bytes) for 35 words");
}

TEST_CASE("top_word allocates nothing but its result") {
    const std::string text = request(35, 20);
    std::string top;
    const auto use = heap_use_of([&] { top = top_word(text); });
    CHECK(top == "a-rather-long-word-number-100");
    CHECK_MESSAGE(use.allocations <= 1, "top_word used the heap " << use.allocations << " times (" << use.bytes << " bytes) for 35 words");
}
