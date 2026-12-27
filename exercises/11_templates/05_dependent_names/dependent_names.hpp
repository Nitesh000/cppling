// dependent_names: Bug hunt: names the compiler can't guess
//
// The compiler reads a template twice: once when it is defined, with T still
// unknown, and once for every real T. In the first round it meets names that
// depend on T, and it has to make assumptions. Three rules follow from that:
//
// 1. `T::something` counts as a value, not as a type. When it is a type, say so:
//
//        typename T::size_type n = 0;
//
// 2. In `object.name<...`, the `<` counts as "less than" if the type of the
//    object depends on T. When `name` is a template, say so:
//
//        int i = object.template get<int>();
//
// 3. A plain name is not looked up in a base class that depends on T, because
//    nobody knows yet what is in there. Two things make the name dependent, so
//    that it waits for the second round:
//
//        this->title();     or     Base<T>::title();
//
// Without that, you get an error if you are lucky. If you are unlucky, another
// function with that name exists somewhere, and gets called.
//
// YOUR TASK: this file doesn't compile. Repair it. When it compiles, there is
// one more bug to find: the messages of a Downloader end up in the wrong place.
// Don't rename anything, and don't remove any function.
//
// Check it:  ./cppling check dependent_names
// Stuck?     ./cppling hint dependent_names

#pragma once

#include <string>
#include <vector>

// The log of the whole program.
inline std::vector<std::string> program_log;

inline void log(const std::string& message) { program_log.push_back(message); }

// Joins the elements of any container of strings: "a, b, c".
template <typename Container>
std::string join(const Container& words) {
    std::string result;
    Container::const_iterator it = words.begin();
    while (it != words.end()) {
        if (it != words.begin()) result += ", ";
        result += *it;
        ++it;
    }
    return result;
}

// Reads a setting from any source that has a member template `read<T>(name)`.
template <typename Source>
int read_port(const Source& source) {
    int port = source.read<int>("port");
    return port > 0 ? port : 80;
}

// Gives a class its own log. Sink is any type with `write(std::string)`.
template <typename Sink>
class Logging {
public:
    const Sink& sink() const { return sink_; }

protected:
    void log(const std::string& message) { sink_.write(message); }

private:
    Sink sink_;
};

template <typename Sink>
class Downloader : public Logging<Sink> {
public:
    void download(const std::string& url) {
        ++count_;
        log("download " + std::to_string(count_) + ": " + url);
    }

private:
    int count_ = 0;
};
