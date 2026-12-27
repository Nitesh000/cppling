/* The contract between the program and its plug-ins, in plain C. Not part of the
   task. Old plug-ins exist, compiled years ago, that nobody can compile again. */
#ifndef PLUGIN_ABI_H
#define PLUGIN_ABI_H

#include <stddef.h>
#include <stdint.h>

#define PLUGIN_ABI_MAJOR 1

#ifdef __cplusplus
extern "C" {
#endif

typedef struct plugin_state plugin_state; /* only the plug-in knows what is inside */

typedef struct plugin_api {
    uint32_t struct_size; /* sizeof(plugin_api), as the PLUG-IN was compiled */
    uint32_t abi_major;   /* PLUGIN_ABI_MAJOR, as the plug-in was compiled */

    /* since 1.0 */
    plugin_state* (*create)(void);     /* NULL if it fails */
    void (*destroy)(plugin_state*);
    /* Writes at most `capacity` bytes to `out`, without a 0 at the end. Always
       stores the full length in *length. Returns 0 if everything went well,
       1 if the buffer was too small, any other number for an error. */
    int (*transform)(plugin_state*, const char* in, size_t in_length, char* out, size_t capacity, size_t* length);

    /* since 1.1: the plug-in's name, or NULL. Older plug-ins have a shorter struct. */
    const char* (*name)(void);
} plugin_api;

#ifdef __cplusplus
}
#endif
#endif
