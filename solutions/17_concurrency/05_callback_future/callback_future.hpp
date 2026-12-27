// callback_future: solution

#pragma once

#include <exception>
#include <functional>
#include <future>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "downloader.hpp"

struct DownloadError : std::runtime_error {
    explicit DownloadError(int s) : std::runtime_error("download failed with status " + std::to_string(s)), status(s) {}
    int status;
};

inline int total_price(const std::vector<std::string>& items, const std::function<int(const std::string&)>& price_of) {
    // Two loops. With get() in the first one, each request would wait for the one before it. The same happens if you
    // throw the future away: the destructor of a future from std::async waits for the result.
    std::vector<std::future<int>> prices;
    prices.reserve(items.size());
    // Say launch::async. Without it the library may choose "deferred": run the function later, inside get().
    for (const auto& item : items) prices.push_back(std::async(std::launch::async, [&] { return price_of(item); }));

    int sum = 0;
    for (auto& price : prices) sum += price.get();  // rethrows, and the remaining futures wait in their destructors
    return sum;
}

inline std::future<std::string> download(Downloader& downloader, const std::string& url) {
    // The promise must live until a callback runs, long after this function has returned, and two callbacks share
    // it. That is what shared_ptr is for. (std::function also insists on copyable lambdas, and a promise can only
    // be moved. C++23's std::move_only_function lifts that, once all compilers have it.)
    auto promise = std::make_shared<std::promise<std::string>>();
    auto result = promise->get_future();
    downloader.start(
        url,  //
        [promise](std::string text) { promise->set_value(std::move(text)); },
        [promise](int status) { promise->set_exception(std::make_exception_ptr(DownloadError(status))); });
    return result;
    // If a promise is destroyed without an answer, get() throws std::future_error (broken_promise). So nobody waits
    // for ever, even when a library forgets to call back.
}
