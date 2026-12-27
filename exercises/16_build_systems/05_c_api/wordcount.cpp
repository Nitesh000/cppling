#include "wordcount.h"

#include "word_counter.hpp"

// The struct that the header only announces. C code never sees this.
struct wc_counter {
    WordCounter words;
};

wc_counter* wc_create(void) {
    // TODO
    return nullptr;
}

void wc_destroy(wc_counter* counter) {
    // TODO
    (void)counter;
}

int wc_add(wc_counter* counter, const char* text) {
    // TODO
    (void)counter;
    (void)text;
    return WC_ERROR;
}

size_t wc_count(const wc_counter* counter, const char* word) {
    // TODO
    (void)counter;
    (void)word;
    return 0;
}
