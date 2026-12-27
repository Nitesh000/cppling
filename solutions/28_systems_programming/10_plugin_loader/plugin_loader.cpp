// plugin_loader: solution

#include "plugin_loader.hpp"

#include <dlfcn.h>

#include <cstddef>
#include <string>
#include <string_view>

Plugin::Plugin(const std::string& path) {
    // RTLD_NOW resolves everything at once, so a missing function is an error here
    // and not a crash some days later. RTLD_LOCAL keeps the plugin's symbols to
    // itself: that's why four plugins can all export "plugin_entry".
    library_ = ::dlopen(path.c_str(), RTLD_NOW | RTLD_LOCAL);
    if (!library_) {
        const char* why = ::dlerror();
        throw PluginError(why ? why : "can't load " + path);
    }

    // From here on every error must unload the library. A unique_ptr with dlclose
    // as its deleter is the alternative when there are more steps.
    const auto fail = [this](const std::string& why) {
        ::dlclose(library_);
        throw PluginError(why);
    };

    void* symbol = ::dlsym(library_, "plugin_entry");
    if (!symbol) fail(path + " is not a plugin: it has no plugin_entry");
    api_ = reinterpret_cast<plugin_entry_fn>(symbol)();

    // Look at nothing but `version` before this check. The struct of an older
    // plugin is shorter: `create` would be some random bytes behind it.
    if (api_->version != PLUGIN_API_VERSION)
        fail(path + " was built for version " + std::to_string(api_->version) + " of the plugin interface, not " +
             std::to_string(PLUGIN_API_VERSION));

    state_ = api_->create();
}

Plugin::~Plugin() {
    // `destroy` is code inside the library, so it runs before the unloading.
    api_->destroy(state_);
    ::dlclose(library_);
}

// Returns a copy. The char* points into the library, and would dangle after it is
// unloaded.
std::string Plugin::name() const { return api_->name; }

std::string Plugin::transform(std::string_view text) {
    // The caller owns the buffer, so no memory crosses the border between the two
    // sides, which might use different allocators. snprintf works the same way.
    std::string out(256, '\0');
    std::size_t needed = api_->transform(state_, text.data(), text.size(), out.data(), out.size());
    if (needed > out.size()) {
        out.resize(needed);
        needed = api_->transform(state_, text.data(), text.size(), out.data(), out.size());
    }
    out.resize(needed);
    return out;
}
