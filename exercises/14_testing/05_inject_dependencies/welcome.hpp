// inject_dependencies: Code that can be tested
//
// WelcomeService sends a mail to new customers. How would you test it? Each test
// would need a mail server, and somebody who reads the mails. The reason is one
// line: the service *creates* its mailer. It is glued to it.
//
// The cure is called dependency injection, a big name for a small idea: whatever
// your class needs from the outside world is handed to its constructor. An abstract
// class describes what is needed, and says nothing about how it is done:
//
//                    +---------------+
//     Service -----> |  <interface>  |        the service knows only this
//                    +---------------+
//                      ^           ^
//               the real one    a fake one, for the tests: writes calls into a list
//
// This also makes the class more flexible. If you change to another mail provider,
// or to text messages, the service doesn't notice.
//
// YOUR TASK: refactor this file.
//   1. Add an abstract class MailSender with one pure virtual function
//          void send(const std::string& to, const std::string& subject, const std::string& body)
//      and a virtual destructor.
//   2. Add SmtpSender, a MailSender that is created from a server name and passes
//      the mails on to an SmtpMailer.
//   3. WelcomeService gets a MailSender& in its constructor, and nothing else. It
//      doesn't own it, and doesn't know SmtpMailer any more.
// What `welcome` does must stay the same.
//
// Check it:  ./cppling check inject_dependencies
// Stuck?     ./cppling hint inject_dependencies

#pragma once

#include <stdexcept>
#include <string>
#include <utility>

#include "mailer.hpp"

class WelcomeService {
public:
    // Sends the first mail. False if the address makes no sense or if sending
    // failed. A failure must not stop the registration of the customer.
    bool welcome(const std::string& name, const std::string& address) {
        const auto at = address.find('@');
        if (at == std::string::npos || at == 0 || at + 1 == address.size()) return false;
        try {
            mailer_.deliver(address, "Welcome!", "Hello " + (name.empty() ? "there" : name) + ", nice to meet you.");
            ++sent_;
            return true;
        } catch (const std::exception&) {
            return false;
        }
    }

    int sent() const { return sent_; }

private:
    SmtpMailer mailer_{"smtp.example.com"};
    int sent_ = 0;
};
