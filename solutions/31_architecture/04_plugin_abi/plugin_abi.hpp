// plugin_abi: solution

#pragma once

#include "plugin_abi.h"

#include <algorithm>
#include <cstddef>
#include <cstring>
#include <memory>
#include <stdexcept>
#include <string>

class Plugin {
public:
    explicit Plugin(const plugin_api* api) : api_(checked(api)), state_(api->create(), api->destroy) {
        if (!state_) throw std::runtime_error("the plug-in could not start");
    }

    std::string name() const {
        // Never test `api_->name != nullptr` first: for an old plug-in that
        // already reads memory which isn't there.
        constexpr std::size_t needed = offsetof(plugin_api, name) + sizeof(api_->name);
        if (api_->struct_size < needed || !api_->name) return "unnamed";
        const char* n = api_->name();
        return n ? n : "unnamed";
    }

    std::string transform(const std::string& in) const {
        // Ask, and ask again with more space if needed. The buffer belongs to us,
        // so no memory has to change its owner at the border. snprintf and most
        // functions of Windows work the same way.
        std::string out(256, '\0');
        for (;;) {
            std::size_t length = 0;
            const int code = api_->transform(state_.get(), in.data(), in.size(), out.data(), out.size(), &length);
            const bool too_small = code == 1 && length > out.size();
            if (code != 0 && !too_small) throw std::runtime_error("the plug-in reported error " + std::to_string(code));
            if (length > out.size() && code == 0) throw std::runtime_error("the plug-in broke the contract");
            out.resize(length);
            if (code == 0) return out;
        }
    }

private:
    static const plugin_api* checked(const plugin_api* api) {
        if (!api) throw std::runtime_error("there is no plug-in");
        // A new major version means that the old rules are off. Even `create`
        // could have other parameters now.
        if (api->abi_major != PLUGIN_ABI_MAJOR) throw std::runtime_error("the plug-in needs another version of this program");
        return api;
    }

    const plugin_api* api_;
    // The deleter is the plug-in's own function, because every library may have a
    // heap of its own. unique_ptr also makes the class impossible to copy.
    std::unique_ptr<plugin_state, void (*)(plugin_state*)> state_;
};

// noexcept is the last safety net: if we forgot something, the program ends here
// and the stack trace shows where.
template <class F>
int transform_safely(F function, const char* in, std::size_t in_length, char* out, std::size_t capacity, std::size_t* length) noexcept {
    try {
        const std::string result = function(std::string(in, in_length));
        *length = result.size();
        if (result.size() > capacity) return 1;
        std::copy(result.begin(), result.end(), out);
        return 0;
    } catch (...) {
        return 2;
    }
}

// In a real program the api comes from dlopen/dlsym (or LoadLibrary): the plug-in
// exports one extern "C" function which returns the pointer to its plugin_api.
