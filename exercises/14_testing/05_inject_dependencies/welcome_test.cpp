#include "welcome.hpp"

#include <doctest/doctest.h>

#include <concepts>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <vector>

// These messages come first, so you know what is missing.
static_assert(std::is_abstract_v<MailSender>, "MailSender should be an interface: its function is pure virtual");
static_assert(std::has_virtual_destructor_v<MailSender>, "somebody may delete a sender through a MailSender*");
static_assert(std::derived_from<SmtpSender, MailSender>, "SmtpSender should be a MailSender");
static_assert(std::constructible_from<WelcomeService, MailSender&>, "WelcomeService should take a MailSender&");
static_assert(!std::default_initializable<WelcomeService>, "a WelcomeService without a sender makes no sense");

namespace {
// The fake: remembers what was sent, and can play a broken network.
class FakeSender : public MailSender {
public:
    struct Mail {
        std::string to, subject, body;
    };
    std::vector<Mail> mails;
    bool broken = false;

    void send(const std::string& to, const std::string& subject, const std::string& body) override {
        if (broken) throw std::runtime_error("the network is down");
        mails.push_back({to, subject, body});
    }
};
}  // namespace

TEST_CASE("a new customer gets one mail") {
    FakeSender sender;
    WelcomeService service(sender);
    CHECK(service.welcome("Ada", "ada@example.com"));
    REQUIRE(sender.mails.size() == 1);
    CHECK(sender.mails[0].to == "ada@example.com");
    CHECK(sender.mails[0].subject == "Welcome!");
    CHECK(sender.mails[0].body == "Hello Ada, nice to meet you.");
    CHECK(service.sent() == 1);
}

TEST_CASE("a customer without a name is greeted too") {
    FakeSender sender;
    WelcomeService service(sender);
    CHECK(service.welcome("", "x@example.com"));
    REQUIRE(sender.mails.size() == 1);
    CHECK(sender.mails[0].body == "Hello there, nice to meet you.");
}

TEST_CASE("nothing is sent to impossible addresses") {
    FakeSender sender;
    WelcomeService service(sender);
    for (const std::string address : {"", "ada", "@example.com", "ada@"}) {
        CAPTURE(address);
        CHECK_FALSE(service.welcome("Ada", address));
    }
    CHECK(sender.mails.empty());
    CHECK(service.sent() == 0);
}

TEST_CASE("a broken network is reported, not thrown") {
    FakeSender sender;
    sender.broken = true;
    WelcomeService service(sender);
    CHECK_FALSE(service.welcome("Ada", "ada@example.com"));
    CHECK_MESSAGE(service.sent() == 0, "a mail that failed wasn't sent");
    sender.broken = false;
    CHECK_MESSAGE(service.welcome("Ada", "ada@example.com"), "the service must use our sender, not a copy of it");
    CHECK(service.sent() == 1);
}

TEST_CASE("SmtpSender passes mails on to the real mailer") {
    SmtpSender sender("mail.test");
    MailSender& as_interface = sender;
    CHECK_THROWS_WITH_AS(as_interface.send("a@b", "s", "b"), "no network: can't reach mail.test", std::runtime_error);
}
