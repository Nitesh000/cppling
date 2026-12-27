/* A C program. It is compiled by the C compiler, and tests the interface. */
#include <stdio.h>

#include "wordcount.h"

static int failures = 0;

static void check(int ok, const char* what) {
    printf("%s %s\n", ok ? "ok    " : "FAILED", what);
    fflush(stdout);
    if (!ok) ++failures;
}

int main(void) {
    wc_counter* a = wc_create();
    wc_counter* b = wc_create();
    check(a != NULL && b != NULL, "wc_create returns a new counter");
    if (a == NULL || b == NULL) return 1;
    check(a != b, "two counters are two objects");

    check(wc_add(a, "tick tock tick") == WC_OK, "wc_add accepts normal text");
    check(wc_add(a, "tick") == WC_OK, "wc_add can be called again");
    check(wc_count(a, "tick") == 3, "wc_count finds a word three times");
    check(wc_count(a, "clock") == 0, "an unknown word counts 0");
    check(wc_count(b, "tick") == 0, "counters are independent");

    check(wc_add(NULL, "x") == WC_NULL_ARGUMENT, "wc_add(NULL, text) returns WC_NULL_ARGUMENT");
    check(wc_add(a, NULL) == WC_NULL_ARGUMENT, "wc_add(counter, NULL) returns WC_NULL_ARGUMENT");
    check(wc_count(NULL, "x") == 0, "wc_count(NULL, word) is 0");
    check(wc_count(a, NULL) == 0, "wc_count(counter, NULL) is 0");

    check(wc_add(a, "Donaudampfschifffahrtsgesellschaft") == WC_WORD_TOO_LONG,
          "a word that is too long returns WC_WORD_TOO_LONG");
    check(wc_count(a, "tick") == 3, "the counter still works after an error");

    wc_destroy(a);
    wc_destroy(b);
    wc_destroy(NULL);
    check(1, "wc_destroy(NULL) does nothing");
    return failures == 0 ? 0 : 1;
}
