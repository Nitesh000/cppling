#include "chat_server.hpp"

#include <doctest/doctest.h>
#include <signal.h>

#include <chrono>
#include <string>
#include <utility>

namespace {
[[maybe_unused]] const auto ignored = ::signal(SIGPIPE, SIG_IGN);
using Clock = std::chrono::steady_clock;

// No threads: the tests turn the server's loop themselves.
struct Person {
    ChatServer& server;
    net::Socket socket;
    std::string received;

    explicit Person(ChatServer& s) : server(s), socket(net::connect_tcp(s.port())) {}
    Person(ChatServer& s, const std::string& name) : Person(s) {
        REQUIRE(line() == "name?");
        say(name);
        REQUIRE(line() == "welcome " + name);
    }
    void raw(const std::string& text) { net::send_all(socket.fd(), text); }
    void say(const std::string& text) { raw(text + "\n"); }

    bool closed = false;
    void pull() {
        char buffer[65536];
        ssize_t n;
        while ((n = ::recv(socket.fd(), buffer, sizeof buffer, MSG_DONTWAIT)) > 0) received.append(buffer, static_cast<std::size_t>(n));
        if (n == 0 || (n < 0 && errno != EAGAIN && errno != EWOULDBLOCK)) closed = true;
    }
    // The next line for this person, "(nothing)" or "(closed)".
    std::string line(int limit_ms = 2000) {
        static bool patient = true;  // after the first failure, don't make the learner wait
        auto end = Clock::now() + std::chrono::milliseconds(patient ? limit_ms : 50);
        while (true) {
            pull();
            if (auto at = received.find('\n'); at != std::string::npos) {
                std::string l = received.substr(0, at);
                received.erase(0, at + 1);
                return l;
            }
            if (closed) return "(closed)";
            if (Clock::now() > end) {
                if (limit_ms > 1000) patient = false;
                return "(nothing)";
            }
            server.run_once(2);
        }
    }
};
// Everything up to a private command's answer has been handled when the answer is here.
std::string silence(Person& p) {
    p.say("/who");
    auto l = p.line();
    return l.starts_with("here: ") ? "" : l;
}
void turn_until_clients(ChatServer& s, std::size_t n) {
    auto end = Clock::now() + std::chrono::seconds(2);
    while (s.clients() != n && Clock::now() < end) s.run_once(2);
}
}  // namespace

TEST_CASE("rule 1: the server asks for a name and checks it") {
    ChatServer s;
    Person p(s);
    CHECK(p.line() == "name?");
    for (std::string bad : {"", "a b", "ada!", "12345678901234567", "/who", "\xC3\xA4"}) {
        CAPTURE(bad);
        p.say(bad);
        CHECK(p.line() == "bad name");
    }
    p.say("1234567890abcXYZ");
    CHECK(p.line() == "welcome 1234567890abcXYZ");
}

TEST_CASE("rule 1: two people cannot have the same name") {
    ChatServer s;
    Person ada(s, "ada");
    Person p(s);
    p.line();
    p.say("ada");
    CHECK(p.line() == "name taken");
    p.say("Ada");
    CHECK_MESSAGE(p.line() == "welcome Ada", "capital letters make a different name");
}

TEST_CASE("rule 2 and 3: joining and talking") {
    ChatServer s;
    Person ada(s, "ada");
    Person nameless(s);
    CHECK(nameless.line() == "name?");
    Person bob(s, "bob");
    Person cleo(s, "cleo");
    CHECK(ada.line() == "* bob joined");
    CHECK(ada.line() == "* cleo joined");
    CHECK(bob.line() == "* cleo joined");
    ada.say("hello everybody");
    CHECK(bob.line() == "<ada> hello everybody");
    CHECK(cleo.line() == "<ada> hello everybody");
    CHECK_MESSAGE(silence(ada) == "", "the speaker doesn't get the message");
    bob.say("");
    bob.say(" spaces  stay ");
    CHECK_MESSAGE(ada.line() == "<bob>  spaces  stay ", "empty lines are ignored, everything else is passed on unchanged");
    CHECK_MESSAGE(nameless.line(30) == "(nothing)", "a client without a name gets no chat messages");
}

TEST_CASE("rule 4: the commands") {
    ChatServer s;
    Person bob(s, "bob");
    Person ada(s, "ada");
    CHECK(bob.line() == "* ada joined");
    bob.say("/who");
    CHECK(bob.line() == "here: ada, bob");
    bob.say("/msg ada psst, a secret");
    CHECK(ada.line() == "[bob] psst, a secret");
    bob.say("/msg nobody hi");
    CHECK(bob.line() == "no such user nobody");
    for (std::string bad : {"/", "/dance", "/msg", "/msg ada", "/msg ada ", "/whoever"}) {
        CAPTURE(bad);
        bob.say(bad);
        CHECK(bob.line() == "bad command");
    }
    CHECK_MESSAGE(silence(ada) == "", "commands are not chat messages");
    bob.say("/quit");
    CHECK(bob.line() == "(closed)");
    CHECK(ada.line() == "* bob left");
}

TEST_CASE("rule 5: leaving") {
    ChatServer s;
    Person ada(s, "ada");
    {
        Person bob(s, "bob");
        CHECK(ada.line() == "* bob joined");
        Person nameless(s);
        nameless.line();
        bob.say("bye");
    }
    CHECK_MESSAGE(ada.line() == "<bob> bye", "the last words count, even when the client has gone already");
    CHECK(ada.line() == "* bob left");
    turn_until_clients(s, 1);
    CHECK(s.clients() == 1);
    CHECK_MESSAGE(silence(ada) == "", "somebody without a name leaves silently");
    Person bob(s, "bob");
    CHECK_MESSAGE(ada.line() == "* bob joined", "the name is free again");
}

TEST_CASE("rule 6: lines may arrive in pieces, several at once, and with \\r\\n") {
    ChatServer s;
    Person ada(s, "ada");
    Person bob(s);
    bob.line();
    bob.raw("b");
    for (int i = 0; i < 5; ++i) s.run_once(2);
    bob.raw("ob\r\none\r\ntwo\nthr");
    CHECK(bob.line() == "welcome bob");
    CHECK(ada.line() == "* bob joined");
    CHECK(ada.line() == "<bob> one");
    CHECK(ada.line() == "<bob> two");
    bob.raw("ee\n");
    CHECK(ada.line() == "<bob> three");
}

TEST_CASE("nothing after /quit is handled") {
    ChatServer s;
    Person ada(s, "ada");
    Person bob(s, "bob");
    CHECK(ada.line() == "* bob joined");
    bob.raw("/quit\nghost message\n");
    CHECK(ada.line() == "* bob left");
    CHECK(silence(ada) == "");
}

TEST_CASE("rule 7: an endless line") {
    ChatServer s;
    Person ada(s, "ada");
    Person bob(s, "bob");
    CHECK(ada.line() == "* bob joined");
    std::string longest(ChatServer::max_line, 'x');
    bob.say(longest);
    CHECK_MESSAGE(ada.line() == "<bob> " + longest, "exactly max_line characters are allowed");
    bob.raw(std::string(2 * ChatServer::max_line, 'y'));
    CHECK(ada.line() == "* bob left");
    turn_until_clients(s, 1);
    CHECK(s.clients() == 1);
}

TEST_CASE("rule 7: somebody who never reads doesn't stop the others") {
    ChatServer s;
    Person ada(s, "ada");
    Person sleepy(s, "sleepy");
    Person bob(s, "bob");
    CHECK(ada.line() == "* sleepy joined");
    CHECK(ada.line() == "* bob joined");
    std::string text(500, 'z');
    bool left = false;
    auto end = Clock::now() + std::chrono::seconds(6);
    for (int i = 0; i < 60'000 && !left && Clock::now() < end; ++i) {
        ada.say(text);
        s.run_once(0);
        if (i % 20 != 0) continue;
        bob.pull();
        bob.received.clear();
        ada.pull();
        left = ada.received.find("* sleepy left\n") != std::string::npos;
    }
    CHECK_MESSAGE(left, "megabytes wait for a client that doesn't read, and it is still here");
    ada.received.clear();
    ada.say("/msg bob are you there?");
    std::string l;
    for (int i = 0; i < 100'000 && (l = bob.line()) != "[ada] are you there?"; ++i)
        if (l == "(nothing)" || l == "(closed)") break;
    CHECK(l == "[ada] are you there?");
}

TEST_CASE("an idle server sleeps") {
    ChatServer s;
    Person ada(s, "ada");
    auto start = Clock::now();
    for (int i = 0; i < 5; ++i) s.run_once(30);
    CHECK_MESSAGE(Clock::now() - start >= std::chrono::milliseconds(100), "nothing to do, but poll returns at once: a busy loop");
}
