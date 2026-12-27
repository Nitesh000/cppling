#pragma once

#include <stdexcept>
#include <string>

// Pretend that this is a library which sends real letters through the internet.
class SmtpMailer {
public:
    explicit SmtpMailer(std::string server) : server_(std::move(server)) {}

    void deliver(const std::string& to, const std::string& subject, const std::string& body) {
        (void)to, (void)subject, (void)body;
        throw std::runtime_error("no network: can't reach " + server_);
    }

private:
    std::string server_;
};
