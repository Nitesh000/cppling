// A photo that counts how often it is copied and moved. You don't need to change this file.
#pragma once

#include <string>
#include <utility>

struct Photo {
    std::string name;
    int width = 0;
    int height = 0;

    static inline int copies = 0;
    static inline int moves = 0;

    Photo(std::string n, int w, int h) : name(std::move(n)), width(w), height(h) {}
    Photo(const Photo& o) : name(o.name), width(o.width), height(o.height) { ++copies; }
    Photo(Photo&& o) noexcept : name(std::move(o.name)), width(o.width), height(o.height) { ++moves; }
    Photo& operator=(const Photo& o) {
        name = o.name;
        width = o.width;
        height = o.height;
        ++copies;
        return *this;
    }
    Photo& operator=(Photo&& o) noexcept {
        name = std::move(o.name);
        width = o.width;
        height = o.height;
        ++moves;
        return *this;
    }

    long pixels() const { return long(width) * height; }
};
