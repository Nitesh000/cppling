// c_api_wrapper: A C++ coat for a C library
//
// Operating systems, databases and graphics drivers speak C. C has no
// destructors, no exceptions and no lambdas, so its libraries follow habits you
// will meet everywhere:
//
//   - an opaque pointer from `xxx_open`, which you must give to `xxx_close`
//   - an error code as the result
//   - memory that must go back to THEIR free function
//   - callbacks: a plain function pointer, plus a `void* user` that the library
//     hands back unchanged. That pointer is how your own data gets in:
//
//         int count_one(const char*, const char*, void* user) {
//             ++*static_cast<int*>(user);
//             return 0;
//         }
//         int n = 0;
//         kv_each(db, count_one, &n);
//
// A lambda WITHOUT captures converts to a function pointer, one with captures
// doesn't. And one hard rule: an exception must never fly through C code. The C
// code in the middle would be left half done, with its locks still held.
//
// YOUR TASK: read kv.h, then complete `Store`, so that its users never see C:
//   - the constructor opens, the store closes itself, moving works, copying is
//     impossible
//   - `set` throws std::runtime_error with the text from kv_strerror on an error
//   - `get` returns nullopt for a missing key, throws on other errors, and
//     leaks nothing
//   - `for_each` calls any callable with (std::string_view key, std::string_view
//     value). If it throws, the iteration stops, and the caller of `for_each`
//     gets that same exception, with the store still usable.
//
// Check it:  ./cppling check c_api_wrapper
// Stuck?     ./cppling hint c_api_wrapper

#pragma once

#include "kv.h"

#include <exception>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>

class Store {
public:
    Store() {
        // TODO
    }

    void set(const std::string& key, const std::string& value) {
        (void)key, (void)value;  // TODO
    }

    std::optional<std::string> get(const std::string& key) const {
        (void)key;
        return std::nullopt;  // TODO
    }

    template <class F>
    void for_each(F&& visit) const {
        (void)visit;  // TODO
    }

private:
    // TODO: who owns the kv*?
};
