// dependent_names: solution

#pragma once

#include <string>
#include <vector>

inline std::vector<std::string> program_log;

inline void log(const std::string& message) { program_log.push_back(message); }

template <typename Container>
std::string join(const Container& words) {
    std::string result;
    // `typename`: const_iterator is a type. In everyday code, `auto it = ...`
    // avoids the question. Since C++20 the word may be left out in places where
    // only a type can stand, for example as a return type.
    typename Container::const_iterator it = words.begin();
    while (it != words.end()) {
        if (it != words.begin()) result += ", ";
        result += *it;
        ++it;
    }
    return result;
}

template <typename Source>
int read_port(const Source& source) {
    // `template`: without it, this reads as (source.read < int) > ("port").
    // Library authors often offer a free function to spare users this line:
    // that is why it is std::get<0>(tuple) and not tuple.get<0>().
    int port = source.template read<int>("port");
    return port > 0 ? port : 80;
}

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
        // `this->` makes the name wait until Sink is known, so the member of the
        // base class is found. The plain `log` had been bound in the first
        // round already, to the only `log` in sight: the global function.
        // Another way: write `using Logging<Sink>::log;` once in the class.
        this->log("download " + std::to_string(count_) + ": " + url);
    }

private:
    int count_ = 0;
};
