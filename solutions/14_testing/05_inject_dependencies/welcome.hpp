// inject_dependencies: solution

#pragma once

#include <stdexcept>
#include <string>
#include <utility>

#include "mailer.hpp"

// The interface belongs to the service, not to the mail library. It says what the
// service needs, in the service's words. Keep such interfaces small: every function
// here must be written again in every fake.
class MailSender {
public:
    virtual ~MailSender() = default;
    virtual void send(const std::string& to, const std::string& subject, const std::string& body) = 0;
};

// The only class that knows the library. It does no thinking, so it is fine that
// the unit tests hardly touch it. In a real project this belongs in its own file,
// and then welcome.hpp doesn't include mailer.hpp any more.
class SmtpSender : public MailSender {
public:
    explicit SmtpSender(std::string server) : mailer_(std::move(server)) {}

    void send(const std::string& to, const std::string& subject, const std::string& body) override {
        mailer_.deliver(to, subject, body);
    }

private:
    SmtpMailer mailer_;
};

class WelcomeService {
public:
    // A reference says: you must give me one, and I don't own it. The caller makes
    // sure that the sender lives longer than the service. When that is hard to
    // promise, take a std::unique_ptr or std::shared_ptr instead. `explicit` avoids
    // that a sender silently turns into a service.
    //
    // Other ways to do the same: a template parameter (no virtual call, but longer
    // error messages), or a std::function when there is only one operation.
    explicit WelcomeService(MailSender& sender) : sender_(sender) {}

    bool welcome(const std::string& name, const std::string& address) {
        const auto at = address.find('@');
        if (at == std::string::npos || at == 0 || at + 1 == address.size()) return false;
        try {
            sender_.send(address, "Welcome!", "Hello " + (name.empty() ? "there" : name) + ", nice to meet you.");
            ++sent_;
            return true;
        } catch (const std::exception&) {
            return false;
        }
    }

    int sent() const { return sent_; }

private:
    MailSender& sender_;
    int sent_ = 0;
};
