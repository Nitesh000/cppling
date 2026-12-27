// ports_password_reset: A core that knows no database
//
// In many programs the rules of the business sit in the middle of SQL, HTTP and
// mail code. Then you can't test a rule without a database, and you can't change
// the database without touching the rules.
//
// HEXAGONAL ARCHITECTURE ("ports and adapters") turns the arrows around. The core
// says what it needs as small interfaces, the PORTS. ADAPTERS on the outside
// implement them. All dependencies point to the inside:
//
//     HTTP handler --> [ ResetService ] <-- PostgresUsers   (is a Users)
//                      [ knows only   ] <-- SmtpMailer      (is a Mailer)
//                      [ ports.hpp    ] <-- SystemClock     (is a Clock)
//
// The tests use other adapters: a map, a list of mails, a clock that stands
// still until you move it. No server, no waiting.
//
// YOUR TASK: open ports.hpp, then write the core and one adapter.
//   MemoryUsers         a Users that keeps everything in memory. save()
//                       replaces the user with the same email
//   request(email)      sends a mail with the text "Your code: <token>". If nobody
//                       has this email, nothing is sent. The function returns
//                       nothing, so that a stranger can't find out who has an
//                       account. A new code makes older codes of this user useless
//   redeem(token, pw)   sets the new password. A code works once, and for 15
//                       minutes: at exactly 15:00 it is too late.
//                       Results: Ok, InvalidCode (unknown, used, replaced or too
//                       old), WeakPassword (fewer than 8 characters). After
//                       WeakPassword the code can still be used
//
// Check it:  ./cppling check ports_password_reset
// Stuck?     ./cppling hint ports_password_reset

#pragma once

#include "ports.hpp"

#include <chrono>
#include <map>
#include <optional>
#include <string>

class MemoryUsers : public Users {
public:
    std::optional<User> find(const std::string& email) const override {
        // TODO
        return std::nullopt;
    }
    void save(const User& user) override {
        // TODO
    }
};

enum class ResetResult { Ok, InvalidCode, WeakPassword };

class ResetService {
public:
    ResetService(Users& users, Mailer& mailer, const Clock& clock, TokenSource& tokens)
        : users_(users), mailer_(mailer), clock_(clock), tokens_(tokens) {}

    void request(const std::string& email) {
        // TODO
    }

    ResetResult redeem(const std::string& token, const std::string& new_password) {
        // TODO
        return ResetResult::Ok;
    }

private:
    Users& users_;
    Mailer& mailer_;
    const Clock& clock_;
    TokenSource& tokens_;
};
