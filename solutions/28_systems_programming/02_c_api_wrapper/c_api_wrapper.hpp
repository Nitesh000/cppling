// c_api_wrapper: solution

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
        kv* raw = nullptr;
        check(kv_open(&raw));
        db_.reset(raw);
    }

    void set(const std::string& key, const std::string& value) {
        check(kv_set(db_.get(), key.c_str(), value.c_str()));
    }

    std::optional<std::string> get(const std::string& key) const {
        char* raw = nullptr;
        const int code = kv_get(db_.get(), key.c_str(), &raw);
        if (code == KV_NOT_FOUND) return std::nullopt;  // expected, so not an exception
        check(code);
        // Give the string an owner BEFORE anything can throw. The copy into
        // std::string allocates, so it can.
        std::unique_ptr<char, FreeString> owner(raw);
        return std::string(owner.get());
    }

    template <class F>
    void for_each(F&& visit) const {
        // Everything the callback needs travels in one struct behind `user`.
        struct Context {
            std::remove_reference_t<F>* visit;
            std::exception_ptr error;
        } context{&visit, nullptr};

        const int code = kv_each(
            db_.get(),
            [](const char* key, const char* value, void* user) -> int {
                auto& ctx = *static_cast<Context*>(user);
                try {
                    (*ctx.visit)(std::string_view(key), std::string_view(value));
                    return 0;
                } catch (...) {
                    // Park the exception, let the C code finish its work...
                    ctx.error = std::current_exception();
                    return 1;
                }
            },
            &context);

        // ... and let it continue once we are back in C++.
        if (context.error) std::rethrow_exception(context.error);
        check(code);
    }

private:
    static void check(int code) {
        if (code != KV_OK) throw std::runtime_error(kv_strerror(code));
    }

    // unique_ptr with a deleter gives us closing, moving and "no copies" for
    // free: rule of zero. This is the standard way to wrap a C handle.
    struct Close {
        void operator()(kv* db) const { kv_close(db); }
    };
    struct FreeString {
        void operator()(char* s) const { kv_free_string(s); }
    };
    std::unique_ptr<kv, Close> db_;
};
