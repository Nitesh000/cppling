// Puts the number of the call in front: "1:hello", then "2:hello".
// It has its own state, and it also exports how many states are alive.
#include "plugin_api.h"

#include <stdlib.h>

extern "C" int live_states;
int live_states = 0;

namespace {
void* create() {
    ++live_states;
    return calloc(1, sizeof(int));
}
void destroy(void* state) {
    --live_states;
    free(state);
}
size_t transform(void* state, const char* text, size_t length, char* out, size_t capacity) {
    const int n = ++*static_cast<int*>(state);
    for (size_t i = 0; i < length + 2 && i < capacity; ++i)
        out[i] = i == 0 ? static_cast<char>('0' + n % 10) : i == 1 ? ':' : text[i - 2];
    return length + 2;
}
const plugin_api api{PLUGIN_API_VERSION, "counter", create, destroy, transform};
}  // namespace

extern "C" const plugin_api* plugin_entry(void) { return &api; }
