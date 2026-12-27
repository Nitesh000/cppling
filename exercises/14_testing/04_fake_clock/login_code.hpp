#pragma once

#include <chrono>
#include <functional>
#include <string>
#include <utility>

using Clock = std::function<std::chrono::steady_clock::time_point()>;

// A code that was sent to a phone, for one login.
//
//   - It is valid for 5 minutes. After exactly 5 minutes it isn't valid any more.
//   - It works once.
//   - After 3 wrong attempts it is locked, and even the right code is refused.
class LoginCode {
public:
    // Real code passes std::chrono::steady_clock::now.
    LoginCode(std::string code, Clock now) : code_(std::move(code)), now_(std::move(now)), created_(now_()) {}

    bool expired() const { return now_() - created_ >= std::chrono::minutes(5); }

    // True if the login is allowed.
    bool try_login(const std::string& code) {
        if (expired()) return false;
        if (used_) return false;
        if (wrong_attempts_ >= 3) return false;
        if (code != code_) {
            ++wrong_attempts_;
            return false;
        }
        used_ = true;
        return true;
    }

private:
    std::string code_;
    Clock now_;
    std::chrono::steady_clock::time_point created_;
    int wrong_attempts_ = 0;
    bool used_ = false;
};
