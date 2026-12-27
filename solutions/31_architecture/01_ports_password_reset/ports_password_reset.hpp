// ports_password_reset: solution

#pragma once

#include "ports.hpp"

#include <chrono>
#include <map>
#include <optional>
#include <string>

// An adapter: it translates between a port and one technology, here a std::map.
// It contains no rules. PostgresUsers would look the same from the outside.
class MemoryUsers : public Users {
public:
    std::optional<User> find(const std::string& email) const override {
        auto it = users_.find(email);
        if (it == users_.end()) return std::nullopt;
        return it->second;
    }
    void save(const User& user) override { users_.insert_or_assign(user.email, user); }

private:
    std::map<std::string, User> users_;
};

enum class ResetResult { Ok, InvalidCode, WeakPassword };

class ResetService {
public:
    static constexpr Seconds lifetime = std::chrono::minutes(15);

    ResetService(Users& users, Mailer& mailer, const Clock& clock, TokenSource& tokens)
        : users_(users), mailer_(mailer), clock_(clock), tokens_(tokens) {}

    void request(const std::string& email) {
        if (!users_.find(email)) return;
        const std::string token = tokens_.next();
        // The key is the email, so a new code replaces the old one by itself.
        // Good data structures make rules disappear.
        pending_.insert_or_assign(email, Pending{token, clock_.now() + lifetime});
        mailer_.send(email, "Your code: " + token);
    }

    ResetResult redeem(const std::string& token, const std::string& new_password) {
        for (auto it = pending_.begin(); it != pending_.end(); ++it) {
            if (it->second.token != token) continue;
            if (clock_.now() >= it->second.expires) {
                pending_.erase(it);
                return ResetResult::InvalidCode;
            }
            if (new_password.size() < 8) return ResetResult::WeakPassword;
            users_.save({it->first, new_password});
            pending_.erase(it);
            return ResetResult::Ok;
        }
        return ResetResult::InvalidCode;
    }

private:
    struct Pending {
        std::string token;
        Seconds expires;
    };

    Users& users_;
    Mailer& mailer_;
    const Clock& clock_;
    TokenSource& tokens_;
    // With more than one server this must be stored outside of the process, so in
    // a real system it would be one more port. There you store only a hash of the
    // code, and make many attempts impossible with a rate limit.
    std::map<std::string, Pending> pending_;
};

// Don't overdo it. A port makes sense for things that are slow, random, or
// owned by somebody else. An interface for every small class only adds noise.
