// plugin_loader: Code that arrives at run time
//
// Browsers, editors and databases load PLUGINS: shared libraries (.so, .dylib)
// that were not there when the program was built. The system offers this for it:
//
//     void* lib = dlopen("./my.plugin", RTLD_NOW | RTLD_LOCAL);
//     void* sym = dlsym(lib, "some_name");   // look up a symbol by its name
//     const char* why = dlerror();           // text for the last error
//     dlclose(lib);                          // the code disappears from memory
//
// The compiler can't help you here. dlsym returns a `void*`, and YOU promise
// what it points to: `reinterpret_cast<the_function_type>(sym)`. So plugins use
// a contract written in plain C, with `extern "C"` names (C++ would change the
// name) and a version number in the first place.
//
// This exercise is a small CMake project: CMakeLists.txt builds four plugins and
// the tests. Read plugin_api.h, the contract, and plugin_loader.hpp.
//
// YOUR TASK: complete the members of `Plugin` below.
//   - PluginError should say why: the text of dlerror for a file that can't be
//     loaded, and a text with the word "version" for a wrong version.
//   - A constructor that throws doesn't run the destructor. Unload the library
//     yourself before you throw.
//   - The result of `transform` may be longer than you expect. It must not call
//     the plugin twice if the result fits into 256 bytes.
//   - Think about the order in the destructor: where does the code of `destroy`
//     live?
//
// Check it:  ./cppling check plugin_loader
// Stuck?     ./cppling hint plugin_loader

#include "plugin_loader.hpp"

#include <dlfcn.h>

#include <cstddef>
#include <string>
#include <string_view>

Plugin::Plugin(const std::string& path) {
    (void)path;  // TODO
}

Plugin::~Plugin() {
    // TODO
}

std::string Plugin::name() const {
    return "";  // TODO
}

std::string Plugin::transform(std::string_view text) {
    (void)text;
    return "";  // TODO
}
