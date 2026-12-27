/* The contract between the program and its plugins. It is plain C on purpose:
   plugins may come from another compiler, or another language. */
#ifndef PLUGIN_API_H
#define PLUGIN_API_H

#include <stddef.h>

#define PLUGIN_API_VERSION 2

typedef struct plugin_api {
    int version;      /* the PLUGIN_API_VERSION it was built with. Check it first. */
    const char* name; /* lives as long as the plugin is loaded */
    void* (*create)(void);
    void (*destroy)(void* state);
    /* Writes at most `capacity` bytes to `out`, without a zero at the end.
       Returns how many bytes the complete result has. */
    size_t (*transform)(void* state, const char* text, size_t length, char* out, size_t capacity);
} plugin_api;

/* Every plugin exports exactly one function, with this type and the name
   "plugin_entry". */
typedef const plugin_api* (*plugin_entry_fn)(void);

#endif
