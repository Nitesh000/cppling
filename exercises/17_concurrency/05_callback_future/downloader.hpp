// A pretend network library with callbacks, as many C libraries and older C++ libraries have. Nothing to change.
#pragma once

#include <functional>
#include <map>
#include <string>
#include <thread>
#include <utility>
#include <vector>

class Downloader {
public:
    using Done = std::function<void(std::string text)>;
    using Failed = std::function<void(int status)>;

    explicit Downloader(std::map<std::string, std::string> pages) : pages_(std::move(pages)) {}

    // Returns at once. Later, exactly one of the two callbacks is called, from another thread.
    void start(std::string url, Done done, Failed failed) {
        threads_.emplace_back([this, url = std::move(url), done = std::move(done), failed = std::move(failed)] {
            auto page = pages_.find(url);
            if (page == pages_.end())
                failed(404);
            else
                done(page->second);
        });
    }

private:
    std::map<std::string, std::string> pages_;
    std::vector<std::jthread> threads_;
};
