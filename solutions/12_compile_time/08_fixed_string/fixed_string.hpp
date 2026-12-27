// fixed_string: solution

#pragma once

#include <cstddef>
#include <string>
#include <string_view>

template <std::size_t N>
struct FixedString {
    char data[N] = {};

    constexpr FixedString(const char (&text)[N]) {
        for (std::size_t i = 0; i < N; ++i) data[i] = text[i];
    }

    constexpr std::string_view view() const { return {data, N - 1}; }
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
        return ((Fields::name == Name.view()) || ...);
    }

    // The constraint makes a wrong name an error at the call, and lets other
    // code ask "is there such a field?". C++23 can write both versions as one:
    //     template <FixedString Name> auto& get(this auto& self)
    // ("deducing this", needs GCC 14 or Clang 18).
    template <FixedString Name>
        requires(has<Name>())
    constexpr auto& get() {
        return pick<Name>(*this).value;
    }

    template <FixedString Name>
        requires(has<Name>())
    constexpr const auto& get() const {
        return pick<Name>(*this).value;
    }

    static std::string names() {
        std::string all;
        ((all += (all.empty() ? "" : ", ") + std::string(Fields::name)), ...);
        return all;
    }

private:
    // Name is given and T is deduced: only one of the base classes fits. No
    // comparison is left in the finished program, just an address. Libraries
    // for JSON, SQL and command lines use this to connect names with members.
    template <FixedString Name, typename T>
    static constexpr Field<Name, T>& pick(Field<Name, T>& field) {
        return field;
    }
    template <FixedString Name, typename T>
    static constexpr const Field<Name, T>& pick(const Field<Name, T>& field) {
        return field;
    }
};
