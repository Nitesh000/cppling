// snapshot_sharing: Old versions for free
//
// VALUE SEMANTICS means: a copy is independent. Nobody can change your object
// through theirs. That makes programs easy to understand, especially with threads:
// what never changes needs no lock.
//
// The Document below is IMMUTABLE. `with_page` doesn't change it, it returns a
// new version:
//
//     Document v2 = v1.with_page(3, "new text");     // v1 stays as it is
//
// Undo becomes a list of versions, and a background thread can save v1 while the
// user works on v2. The price: right now each version copies ALL pages. For a
// book of 1000 pages that is far too slow.
//
// But 999 of the 1000 pages are the same. What can't change can be SHARED:
//
//     v1: [ * | * | * ]
//           |   |   |
//          p1  p2  p3        two versions, four pages in memory
//           |       |
//     v2: [ * | * | * ]
//               |
//              p2'
//
// Git stores your commits like this, and so do React, Clojure and many databases.
//
// YOUR TASK: make it fast, and keep it immutable. The tests count copies:
//   - a new version may not copy a single Page
//   - copying a whole Document doesn't copy pages either
//   - pages that weren't changed have the same address in both versions
// The public functions stay as they are. `const` has to stay honest: no
// const_cast, and no `mutable`.
//
// Check it:  ./cppling check snapshot_sharing
// Stuck?     ./cppling hint snapshot_sharing

#pragma once

#include "page.hpp"

#include <cstddef>
#include <string>
#include <utility>
#include <vector>

class Document {
public:
    Document() = default;

    std::size_t size() const { return pages_.size(); }
    const Page& page(std::size_t i) const { return pages_.at(i); }

    Document with_page(std::size_t i, std::string text) const {
        Document next = *this;
        next.pages_.at(i) = Page(std::move(text));
        return next;
    }

    Document with_new_page(std::string text) const {
        Document next = *this;
        next.pages_.push_back(Page(std::move(text)));
        return next;
    }

    Document without_page(std::size_t i) const {
        Document next = *this;
        next.pages_.at(i);
        next.pages_.erase(next.pages_.begin() + static_cast<std::ptrdiff_t>(i));
        return next;
    }

private:
    std::vector<Page> pages_;
};
