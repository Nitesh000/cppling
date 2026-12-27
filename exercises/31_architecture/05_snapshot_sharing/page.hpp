// A page that counts how often it is copied. Not part of the task.
#pragma once

#include <string>
#include <utility>

struct Page {
    static inline int copies = 0;

    std::string text;

    explicit Page(std::string t) : text(std::move(t)) {}
    Page(const Page& o) : text(o.text) { ++copies; }
    Page& operator=(const Page& o) {
        text = o.text;
        ++copies;
        return *this;
    }
    Page(Page&&) noexcept = default;
    Page& operator=(Page&&) noexcept = default;
};
