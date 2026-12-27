// callback_future: I'll get back to you
//
// A std::future<T> is a ticket for a result that comes later. get() waits for it, and if the work failed with an
// exception, get() throws that exception in YOUR thread. The easiest way to get a ticket is std::async:
//
//     std::future<int> answer = std::async(std::launch::async, [] { return think_for_years(); });
//     have_tea();
//     std::cout << answer.get();
//
// The other end of a future is a std::promise<T>. Whoever has the result fulfils the promise with set_value, or
// breaks the bad news with set_exception(std::make_exception_ptr(some_error)):
//
//     std::promise<int> promise;                     promise.set_value(42);   // in any thread, any time
//     std::future<int> ticket = promise.get_future();
//
// Promises are the bridge from libraries with callbacks to code that simply wants a value.
//
// YOUR TASK:
//   total_price  asks for all prices at the same time, one std::async per item, and returns the sum. If one
//                request fails, the caller gets its exception.
//   download     wraps Downloader::start (see downloader.hpp). It doesn't wait. The future holds the text, or
//                throws a DownloadError with the status.
//
// Check it:  ./cppling check callback_future
// Stuck?     ./cppling hint callback_future

#pragma once

#include <functional>
#include <future>
#include <stdexcept>
#include <string>
#include <vector>

#include "downloader.hpp"

struct DownloadError : std::runtime_error {
    explicit DownloadError(int s) : std::runtime_error("download failed with status " + std::to_string(s)), status(s) {}
    int status;
};

inline int total_price(const std::vector<std::string>& items, const std::function<int(const std::string&)>& price_of) {
    // TODO
    return 0;
}

inline std::future<std::string> download(Downloader& downloader, const std::string& url) {
    // TODO
    std::promise<std::string> promise;
    promise.set_value("TODO");
    return promise.get_future();
}
