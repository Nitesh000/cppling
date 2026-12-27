/* A small key-value library, written in the style of many C libraries.
   You don't change this file, and you should not need to read kv.cpp. */
#ifndef KV_H
#define KV_H

#ifdef __cplusplus
extern "C" {
#endif

typedef struct kv kv; /* opaque: users only ever hold a pointer */

enum { KV_OK = 0, KV_NOT_FOUND = 1, KV_BUSY = 2, KV_BAD_KEY = 3 };

/* Every kv from kv_open must go to kv_close, exactly once. */
int kv_open(kv** out);
void kv_close(kv* db);

/* Keys must not be empty. */
int kv_set(kv* db, const char* key, const char* value);

/* On KV_OK, *out is a new string. The caller must release it with kv_free_string. */
int kv_get(kv* db, const char* key, char** out);
void kv_free_string(char* s);

/* Calls `visit` for each pair, sorted by key, and passes `user` through to it.
   Stops when `visit` returns something other than 0. While this runs, the
   store is locked: other calls return KV_BUSY. */
typedef int (*kv_visitor)(const char* key, const char* value, void* user);
int kv_each(kv* db, kv_visitor visit, void* user);

const char* kv_strerror(int code); /* a constant, never free it */

#ifdef __cplusplus
}
#endif
#endif
