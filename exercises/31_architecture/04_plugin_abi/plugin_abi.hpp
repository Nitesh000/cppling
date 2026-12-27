// plugin_abi: Plug-ins from another decade
//
// A plug-in is a compiled library that your program loads while it runs. Perhaps
// it was built by another company, with another compiler. Then nearly everything
// you love about C++ is dangerous at the border:
//   - std::string and std::vector have a different layout in every standard library
//   - a class with one more virtual function has a different table
//   - memory from one library can't always be freed by another
//   - an exception that leaves the plug-in may end the whole program
//
// What works for decades is a small C interface: functions, plain numbers,
// pointers to opaque things. That is a stable ABI, an application BINARY
// interface. Around it, each side writes a comfortable C++ wrapper:
//
//     program -- Plugin (C++) --> plugin_api (C) --> make_plugin (C++) -- plug-in
//
// A trick for growing: the first field holds the size of the struct. New
// functions are only added at the END. If a field lies behind that size, the
// plug-in is older than the field, and it must not even be read.
//
//     offsetof(point, y) + sizeof(int) <= p->size      // does it have y?
//
// YOUR TASK: read plugin_abi.h, then repair both sides.
//   Plugin (used by the program)
//     - the constructor throws std::runtime_error if the pointer is null, the
//       major version is another one, or create fails
//     - the plug-in's memory is freed by the plug-in, exactly once
//     - name() is "unnamed" for old plug-ins and for NULL
//     - transform works for results of any size, and throws std::runtime_error
//       if the plug-in reports an error
//   transform_safely (used by a plug-in)
//     - calls a normal C++ function and follows the contract of
//       plugin_api::transform. No exception gets out: they become the number 2
//
// Check it:  ./cppling check plugin_abi
// Stuck?     ./cppling hint plugin_abi

#pragma once

#include "plugin_abi.h"

#include <cstddef>
#include <cstdlib>
#include <cstring>
#include <stdexcept>
#include <string>

class Plugin {
public:
    explicit Plugin(const plugin_api* api) : api_(api), state_(api->create()) {}
    ~Plugin() { std::free(state_); }

    std::string name() const { return api_->name(); }

    std::string transform(const std::string& in) const {
        char buffer[64];
        std::size_t length = 0;
        api_->transform(state_, in.data(), in.size(), buffer, sizeof buffer, &length);
        return std::string(buffer, length);
    }

private:
    const plugin_api* api_;
    plugin_state* state_;
};

template <class F>
int transform_safely(F function, const char* in, std::size_t in_length, char* out, std::size_t capacity, std::size_t* length) {
    const std::string result = function(std::string(in, in_length));
    std::memcpy(out, result.data(), result.size());
    *length = result.size();
    return 0;
}
