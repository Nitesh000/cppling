// fixed_string: Text as a template parameter
//
// `std::get<2>(row)` works, but who remembers what number 2 was? We would like
// to write `row.get<"price">()`, checked by the compiler and without any search
// at run time.
//
// A template parameter can be a number, and since C++20 also an object of a
// simple class ("structural": all members public, and simple as well). A
// std::string doesn't qualify, a class with an array of characters does:
//
//     template <FixedString Name>           // the compiler finds the length N
//     struct Tag {};
//     Tag<"price"> t;                       // calls the constructor of
//                                           // FixedString at compile time
//
// Two such objects with the same characters are the same template argument, so
// Tag<"price"> is the same type everywhere in the program.
//
// A Record inherits from all of its fields:
//
//     Record<Field<"name", std::string>, Field<"price", double>>
//               |                             |
//               +-- Field<"name", ...>        +-- Field<"price", ...>
//                   value                         value
//
// To find the right one, let the compiler solve a puzzle: give the whole record
// to a function template that takes a `Field<Name, T>&`, with only Name given.
// Just one base class fits, and the compiler finds T.
//
// YOUR TASK:
//   1. FixedString: the constructor copies the characters. view() returns the
//      text without the closing zero.
//   2. Record::has<"name">() says whether there is such a field.
//   3. Record::get<"name">() returns a reference to the value of the field: a
//      const one for a const record. An unknown name must not compile, and it
//      must be refused by a constraint on `get`, not by an error inside of it.
//   4. Record::names() returns the names of the fields, such as "name, price".
//
// Check it:  ./cppling check fixed_string
// Stuck?     ./cppling hint fixed_string

#pragma once

#include <cstddef>
#include <string>
#include <string_view>

template <std::size_t N>
struct FixedString {
    char data[N] = {};  // with the closing zero

    // Not explicit: a literal has to turn into a FixedString by itself.
    constexpr FixedString(const char (&text)[N]) {
        (void)text;  // TODO
    }

    constexpr std::string_view view() const {
        return {};  // TODO
    }
};

template <FixedString Name, typename T>
struct Field {
    static constexpr std::string_view name = Name.view();
    T value;
};

template <typename... Fields>
struct Record : Fields... {
    template <FixedString Name>
    static constexpr bool has() {
        return false;  // TODO
    }

    // TODO: get, for const records and for others

    static std::string names() {
        return "";  // TODO
    }
};
