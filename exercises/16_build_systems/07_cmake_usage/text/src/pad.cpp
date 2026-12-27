#include "text/pad.hpp"

#include "fill.hpp"

#ifndef TEXT_INTERNAL_TRACE
#error "text itself is built with TEXT_INTERNAL_TRACE"
#endif

namespace text {

std::string pad(std::string s, Width width) {
    if (s.size() < width.characters) s.resize(width.characters, detail::fill);
    return s;
}

}  // namespace text
