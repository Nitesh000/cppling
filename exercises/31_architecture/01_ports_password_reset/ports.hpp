// The ports: what the service needs from the world, in its own words. There is
// no SQL here, no SMTP and no system clock. This file isn't part of the task.
#pragma once

#include <chrono>
#include <optional>
#include <string>

using Seconds = std::chrono::seconds;

struct User {
    std::string email;
    std::string password;  // a real system stores only a slow, salted hash
};

struct Users {
    virtual ~Users() = default;
    virtual std::optional<User> find(const std::string& email) const = 0;
    virtual void save(const User& user) = 0;
};

struct Mailer {
    virtual ~Mailer() = default;
    virtual void send(const std::string& to, const std::string& text) = 0;
};

struct Clock {
    virtual ~Clock() = default;
    virtual Seconds now() const = 0;
};

struct TokenSource {
    virtual ~TokenSource() = default;
    virtual std::string next() = 0;
};
