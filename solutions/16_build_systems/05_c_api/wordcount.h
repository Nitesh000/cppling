/* c_api: solution */
#ifndef WORDCOUNT_H
#define WORDCOUNT_H

#include <stddef.h>

/* The includes stay outside of the block: other people's headers decide about
 * their own language. */
#ifdef __cplusplus
extern "C" {
#endif

/* "Opaque handle": C only gets a pointer. We can change the inside as often as
 * we like. SQLite, curl and OpenSSL all work like this. */
typedef struct wc_counter wc_counter;

enum wc_status {
    WC_OK = 0,
    WC_NULL_ARGUMENT = 1,
    WC_WORD_TOO_LONG = 2,
    WC_ERROR = 3
};

wc_counter* wc_create(void);
void wc_destroy(wc_counter* counter);
int wc_add(wc_counter* counter, const char* text);
size_t wc_count(const wc_counter* counter, const char* word);

#ifdef __cplusplus
}
#endif

#endif
