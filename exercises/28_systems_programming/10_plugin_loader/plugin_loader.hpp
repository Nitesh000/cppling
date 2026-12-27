#pragma once

#include "plugin_api.h"

#include <stdexcept>
#include <string>
#include <string_view>

struct PluginError : std::runtime_error {
    using std::runtime_error::runtime_error;
};

// A loaded plugin with one state. Its code stays in memory as long as this lives.
class Plugin {
public:
    // Throws PluginError if the file can't be loaded, isn't a plugin, or was
    // built for another version of the interface.
    explicit Plugin(const std::string& path);
    ~Plugin();

    Plugin(const Plugin&) = delete;
    Plugin& operator=(const Plugin&) = delete;

    std::string name() const;
    std::string transform(std::string_view text);

private:
    void* library_ = nullptr;
    const plugin_api* api_ = nullptr;
    void* state_ = nullptr;
};
