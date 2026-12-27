// c_api: solution, part 2
#include "wordcount.h"

#include <new>
#include <stdexcept>

#include "word_counter.hpp"

struct wc_counter {
    WordCounter words;
};

// The header is included above, so these definitions get C names as well:
// the first declaration decides. We don't repeat extern "C" here.

wc_counter* wc_create(void) {
    // nothrow only covers `new` itself; the constructor could throw as well.
    try {
        return new wc_counter;
    } catch (...) {
        return nullptr;
    }
}

// `delete` ignores nullptr. Whoever creates also destroys: the caller must not
// call free() on our pointer, it may come from a different allocator.
void wc_destroy(wc_counter* counter) { delete counter; }

int wc_add(wc_counter* counter, const char* text) {
    // std::string(nullptr) would be undefined behaviour, so check first.
    if (!counter || !text) return WC_NULL_ARGUMENT;
    try {
        counter->words.add(text);
        return WC_OK;
    } catch (const std::length_error&) {
        return WC_WORD_TOO_LONG;
    } catch (...) {
        // Always the last line of defence. An exception that reaches a C frame
        // usually ends in std::terminate.
        return WC_ERROR;
    }
}

size_t wc_count(const wc_counter* counter, const char* word) {
    if (!counter || !word) return 0;
    try {
        return counter->words.count(word);  // building the std::string can throw
    } catch (...) {
        return 0;
    }
}
