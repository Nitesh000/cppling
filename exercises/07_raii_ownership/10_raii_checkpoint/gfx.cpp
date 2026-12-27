#include "gfx.hpp"

#include <cstring>
#include <set>

struct gfx_texture {
    int width;
};

namespace {
std::set<const gfx_texture*>& live() {
    static std::set<const gfx_texture*> all;
    return all;
}
int loads = 0;
int wrong_frees = 0;
}  // namespace

gfx_texture* gfx_load(const char* path) {
    // Only .png files exist here. The "picture" is as wide as its path is long.
    const auto n = std::strlen(path);
    if (n < 5 || std::strcmp(path + n - 4, ".png") != 0) return nullptr;
    auto* t = new gfx_texture{static_cast<int>(n)};
    live().insert(t);
    ++loads;
    return t;
}

void gfx_free(gfx_texture* t) {
    if (live().erase(t) == 0) {
        ++wrong_frees;
        return;
    }
    delete t;
}

int gfx_width(const gfx_texture* t) { return t->width; }
int gfx_loads() { return loads; }
int gfx_live() { return static_cast<int>(live().size()); }
int gfx_wrong_frees() { return wrong_frees; }
