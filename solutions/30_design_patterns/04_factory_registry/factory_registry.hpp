// factory_registry: solution

#pragma once

#include <functional>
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
        // The lambda is the only place that knows T. Outside of it, all
        // functions have the same type: that is type erasure at work.
        // try_emplace says whether the name was free, with a single lookup.
        auto [_, is_new] = makers_.try_emplace(name, [](Args... args) -> std::unique_ptr<Base> {
            return std::make_unique<T>(std::forward<Args>(args)...);
        });
        // Overwriting silently would make the result depend on the order in
        // which the linker happens to put the files.
        if (!is_new) throw std::logic_error("the name \"" + name + "\" is already taken");
    }

    std::unique_ptr<Base> create(const std::string& name, Args... args) const {
        auto it = makers_.find(name);
        if (it == makers_.end()) {
            // A typing mistake in a config file is the usual reason to end up
            // here, so the list of valid names is the most helpful answer.
            std::string text = "unknown name \"" + name + "\", known are: ";
            const char* sep = "";
            for (auto& [known, _] : makers_) {
                text += sep + known;
                sep = ", ";
            }
            throw std::out_of_range(text);
        }
        return it->second(std::forward<Args>(args)...);
    }

    std::vector<std::string> names() const {
        std::vector<std::string> out;
        for (auto& [name, _] : makers_) out.push_back(name);
        return out;  // a std::map is sorted already
    }

private:
    // unique_ptr says clearly who owns the new object: the caller.
    std::map<std::string, std::function<std::unique_ptr<Base>(Args...)>> makers_;
};

template <class Base, class... Args>
Registry<Base, Args...>& registry() {
    // Created at the first call, no matter how early that is. Since C++11 this
    // is safe with threads, too.
    static Registry<Base, Args...> instance;
    return instance;
}

// One trap in real projects: if such a file is part of a static library and
// nobody uses a symbol of it, the linker leaves the whole file out, and the
// class never signs up. Linker options (--whole-archive), CMake object
// libraries or one explicit "register_all()" function solve that. Many teams
// prefer the explicit function, because it can be found by reading the code.
template <class Base, class T, class... Args>
struct SignUp {
    explicit SignUp(const std::string& name) { registry<Base, Args...>().template add<T>(name); }
};
