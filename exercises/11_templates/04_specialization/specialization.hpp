// specialization: Exceptions to the rule
//
// Sometimes a type needs its own version of a template. A specialization
// replaces the general pattern for certain types:
//
//     template <typename T> struct Legs             { static constexpr int count = 4; };
//
//     template <>           struct Legs<Bird>       { static constexpr int count = 2; };
//                                                   // full: exactly this type
//     template <typename T> struct Legs<Pair<T>>    { static constexpr int count = 2 * Legs<T>::count; };
//                                                   // partial: a whole family of types
//
// The compiler always takes the version that fits best. This is how `std::hash`
// and `std::formatter` work: the library defines the general template, and you
// add a specialization for your own type.
//
// Functions can't be partially specialized. The usual trick is the one below: a
// small function that hands over to a struct.
//
// YOUR TASK: add specializations of JsonWriter, so that to_json produces JSON:
//     int                          42
//     bool                         true / false
//     std::string                  "text"    (with \" for " and \\ for \)
//     std::vector<T>               [1,2,3]   (no spaces)
//     std::optional<T>             the value, or null
//     std::map<std::string, T>     {"a":1,"b":2}
// T can be any type that to_json knows, also a vector of maps of vectors. Leave
// the general template as it is.
//
// Check it:  ./cppling check specialization
// Stuck?     ./cppling hint specialization

#pragma once

#include <map>
#include <optional>
#include <string>
#include <vector>

template <typename T>
struct JsonWriter {
    static std::string write(const T&) { return "<unknown type>"; }
};

template <typename T>
std::string to_json(const T& value) {
    return JsonWriter<T>::write(value);
}

// TODO: the specializations
