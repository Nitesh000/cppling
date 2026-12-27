// A book that counts its copies. Don't change it.

#pragma once

#include <string>
#include <utility>

struct Book {
    std::string title;

    Book(std::string t) : title(std::move(t)) {}
    Book(const Book& o) : title(o.title) { ++copies; }
    Book(Book&& o) noexcept : title(std::move(o.title)) { o.title = "(moved away)"; }
    Book& operator=(const Book& o) {
        title = o.title;
        ++copies;
        return *this;
    }
    Book& operator=(Book&& o) noexcept {
        title = std::move(o.title);
        o.title = "(moved away)";
        return *this;
    }

    static inline int copies = 0;
};
