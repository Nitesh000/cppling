// factory_registry: Create it by name
//
// A config file says `format = "csv"`, and the program needs the right class
// for it. The first version is a chain of `if (name == "csv") ...` that has to
// know every class. A FACTORY with a REGISTRY turns that around: every class
// signs itself up under a name, and the registry only holds functions that
// create things.
//
//     name        function
//     "csv"  ->   creates a CsvExporter
//     "text" ->   creates a TextExporter
//
// A class can even sign up without anybody calling a function: a global object
// whose constructor does it. It runs before `main`. Look at exporters.cpp.
//
// But in which ORDER do global objects of different .cpp files start? Nobody
// knows, the standard leaves it open. If the registry were a global variable,
// it might not exist yet when the first class signs up. A `static` variable
// INSIDE a function is created when the function is called for the first time:
//
//     Settings& settings() { static Settings s; return s; }
//
// YOUR TASK:
//   - add<T>(name): from now on `create(name, args...)` makes a T. A name that
//     is taken throws std::logic_error, and the first class stays
//   - create(name, args...): unknown names throw std::out_of_range with the text
//         unknown name "xml", known are: csv, text
//   - names(): all names in alphabetical order
//   - registry<Base, Args...>(): the one registry of the program, safe to use
//     before main
//
// Check it:  ./cppling check factory_registry
// Stuck?     ./cppling hint factory_registry

#pragma once

#include <functional>
#include <list>
#include <map>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

template <class Base, class... Args>
class Registry {
public:
    template <class T>
    void add(const std::string& name) {
        // TODO
    }

    std::unique_ptr<Base> create(const std::string& name, Args... args) const {
        // TODO
        return nullptr;
    }

    std::vector<std::string> names() const {
        // TODO
        return {};
    }

private:
    // TODO: what do you need to remember?
};

template <class Base, class... Args>
Registry<Base, Args...>& registry() {
    // TODO: this makes a new registry for every call
    static std::list<Registry<Base, Args...>> all;
    return all.emplace_back();
}

// Signs up T from the constructor of a global object:
//     static const SignUp<Exporter, CsvExporter, char> csv("csv");
template <class Base, class T, class... Args>
struct SignUp {
    explicit SignUp(const std::string& name) { registry<Base, Args...>().template add<T>(name); }
};
