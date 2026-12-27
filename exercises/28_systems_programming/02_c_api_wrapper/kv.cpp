// The library behind kv.h. In real life you would only have the compiled version.
#include "kv.h"

#include <cstdlib>
#include <cstring>
#include <map>
#include <string>

int kv_open_count = 0;     // for the tests
int kv_string_count = 0;   // for the tests

struct kv {
    std::map<std::string, std::string> data;
    bool busy = false;
};

extern "C" {
int kv_open(kv** out) {
    *out = new kv;
    ++kv_open_count;
    return KV_OK;
}
void kv_close(kv* db) {
    if (!db) return;
    --kv_open_count;
    delete db;
}
int kv_set(kv* db, const char* key, const char* value) {
    if (db->busy) return KV_BUSY;
    if (!*key) return KV_BAD_KEY;
    db->data[key] = value;
    return KV_OK;
}
int kv_get(kv* db, const char* key, char** out) {
    if (db->busy) return KV_BUSY;
    auto it = db->data.find(key);
    if (it == db->data.end()) return KV_NOT_FOUND;
    *out = static_cast<char*>(std::malloc(it->second.size() + 1));
    std::memcpy(*out, it->second.c_str(), it->second.size() + 1);
    ++kv_string_count;
    return KV_OK;
}
void kv_free_string(char* s) {
    if (s) --kv_string_count;
    std::free(s);
}
int kv_each(kv* db, kv_visitor visit, void* user) {
    if (db->busy) return KV_BUSY;
    db->busy = true;  // C code has no destructors: this needs the loop to end normally
    for (const auto& [key, value] : db->data)
        if (visit(key.c_str(), value.c_str(), user) != 0) break;
    db->busy = false;
    return KV_OK;
}
const char* kv_strerror(int code) {
    switch (code) {
        case KV_OK: return "ok";
        case KV_NOT_FOUND: return "key not found";
        case KV_BUSY: return "store is busy";
        case KV_BAD_KEY: return "bad key";
        default: return "unknown error";
    }
}
}
