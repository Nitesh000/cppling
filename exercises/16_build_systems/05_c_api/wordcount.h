/* c_api: Speak C with the rest of the world
 *
 * Python, Rust, Go, C#: nearly every language can call C functions, almost none
 * can call C++. So a C++ library often gets a thin C interface.
 *
 * C++ allows overloads, so the compiler hides the parameter types in the name
 * the linker sees: int area(int) becomes _Z4areai. C has no overloads and looks
 * for plain "area". `extern "C"` switches the C++ names off:
 *
 *     extern "C" { int area(int side); }
 *
 * A C compiler doesn't know these words, but it reads this header too! The
 * macro __cplusplus exists only in C++, so #ifdef can hide them from C.
 *
 * YOUR TASK:
 * 1. Here: give the functions C names. The file must stay valid C and C++.
 * 2. In wordcount.cpp: write the functions, using the class WordCounter. An
 *    exception must never leave them: C has no idea what to do with one.
 *
 * Check it:  ./cppling check c_api
 * Stuck?     ./cppling hint c_api
 */
#ifndef WORDCOUNT_H
#define WORDCOUNT_H

#include <stddef.h>

/* C code only gets a pointer to this. It can't look inside. */
typedef struct wc_counter wc_counter;

enum wc_status {
    WC_OK = 0,
    WC_NULL_ARGUMENT = 1, /* a pointer was NULL */
    WC_WORD_TOO_LONG = 2, /* WordCounter threw std::length_error */
    WC_ERROR = 3          /* anything else went wrong */
};

wc_counter* wc_create(void);             /* NULL if there is no memory */
void wc_destroy(wc_counter* counter);    /* NULL is allowed, and does nothing */
int wc_add(wc_counter* counter, const char* text);                 /* a wc_status */
size_t wc_count(const wc_counter* counter, const char* word);      /* 0 for NULL */

#endif
