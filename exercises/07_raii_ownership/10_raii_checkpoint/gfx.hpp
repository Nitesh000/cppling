// A graphics library in the style of C. Don't change it.

#pragma once

struct gfx_texture;

// Loads a picture into video memory. Returns nullptr when there is no such
// file. Every texture must be given to gfx_free, exactly once.
gfx_texture* gfx_load(const char* path);
void gfx_free(gfx_texture* t);
int gfx_width(const gfx_texture* t);

// For the tests.
int gfx_loads();         // successful loads so far
int gfx_live();          // textures that aren't freed yet
int gfx_wrong_frees();   // freed twice, or something that is no texture
