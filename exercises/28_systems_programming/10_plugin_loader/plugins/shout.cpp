// Makes everything upper case and adds "!!!".
#include "plugin_api.h"

namespace {
int dummy_state;
void* create() { return &dummy_state; }
void destroy(void*) {}
size_t transform(void*, const char* text, size_t length, char* out, size_t capacity) {
    for (size_t i = 0; i < length + 3 && i < capacity; ++i) {
        const char c = i < length ? text[i] : '!';
        out[i] = (c >= 'a' && c <= 'z') ? static_cast<char>(c - 'a' + 'A') : c;
    }
    return length + 3;
}
const plugin_api api{PLUGIN_API_VERSION, "shout", create, destroy, transform};
}  // namespace

extern "C" const plugin_api* plugin_entry(void) { return &api; }
