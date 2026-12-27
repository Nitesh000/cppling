// snapshot_sharing: solution

#pragma once

#include "page.hpp"

#include <cstddef>
#include <memory>
#include <string>
#include <utility>
#include <vector>

class Document {
public:
    Document() = default;

    std::size_t size() const { return pages_.size(); }
    const Page& page(std::size_t i) const { return *pages_.at(i); }

    // The code hardly changes. Copying the vector now copies pointers (and
    // increases counters), not texts.
    Document with_page(std::size_t i, std::string text) const {
        Document next = *this;
        next.pages_.at(i) = share(std::move(text));
        return next;
    }

    Document with_new_page(std::string text) const {
        Document next = *this;
        next.pages_.push_back(share(std::move(text)));
        return next;
    }

    Document without_page(std::size_t i) const {
        Document next = *this;
        (void)next.pages_.at(i);  // throws if there is no such page
        next.pages_.erase(next.pages_.begin() + static_cast<std::ptrdiff_t>(i));
        return next;
    }

private:
    // `const Page` is the important word. A shared object that somebody can
    // change is a global variable in disguise. A shared object that nobody can
    // change is as good as a copy.
    using SharedPage = std::shared_ptr<const Page>;

    static SharedPage share(std::string text) { return std::make_shared<const Page>(std::move(text)); }

    std::vector<SharedPage> pages_;
};

// A new version still costs one pointer per page. For millions of entries there
// are trees that share whole branches ("persistent data structures", in C++ for
// example the library immer): a change then costs only O(log n).
