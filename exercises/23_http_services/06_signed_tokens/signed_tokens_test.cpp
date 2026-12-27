#include "signed_tokens.hpp"

#include <doctest/doctest.h>

#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
const std::string key = "a very secret key";

// A byte that counts how often anybody looks at it.
struct Watched {
    unsigned char value = 0;
    static inline int looks = 0;
    explicit operator unsigned char() const {
        ++looks;
        return value;
    }
};
std::vector<Watched> watched(const std::string& s) {
    std::vector<Watched> v;
    for (char c : s) v.push_back({static_cast<unsigned char>(c)});
    return v;
}
int looks(const std::string& a, const std::string& b) {
    Watched::looks = 0;
    (void)constant_time_equal(watched(a), watched(b));
    return Watched::looks;
}
}  // namespace

TEST_CASE("the fingerprint function is the real one") {
    CHECK(crypto::hmac("Jefe", "what do ya want for nothing?") == "5bdcc146bf60754e6a042426089575c75a003f089d2739839dec58b964ec3843");
}

TEST_CASE("an honest user gets in") {
    auto token = sign(key, "ada", 5000);
    CHECK(token.starts_with("ada.5000."));
    CHECK(verify(key, token, 4000) == "ada");
    CHECK(verify(key, token, 4999) == "ada");
}

TEST_CASE("a token expires") {
    auto token = sign(key, "ada", 5000);
    CHECK_MESSAGE(verify(key, token, 5000) == std::nullopt, "from second 5000 on it is invalid");
    CHECK(verify(key, token, 9999) == std::nullopt);
}

TEST_CASE("a changed name is noticed") {
    auto token = sign(key, "ada", 5000);
    CHECK(verify(key, "eva" + token.substr(3), 4000) == std::nullopt);
    CHECK(verify("another key", token, 4000) == std::nullopt);
}

TEST_CASE("nobody can make their own token last longer") {
    auto token = sign(key, "ada", 5000);
    CHECK_MESSAGE(verify(key, "ada.9000" + token.substr(8), 6000) == std::nullopt, "ada changed 5000 into 9000, and it was accepted");
}

TEST_CASE("the whole signature is needed") {
    auto token = sign(key, "ada", 5000);
    for (std::size_t cut = 1; cut <= 64; ++cut) {
        CAPTURE(cut);
        CHECK_MESSAGE(verify(key, token.substr(0, token.size() - cut), 4000) == std::nullopt, "accepted with this many digits missing");
    }
    CHECK_MESSAGE(verify(key, "admin.9999999999.", 4000) == std::nullopt, "a badge without any signature");
    CHECK(verify(key, token + "0", 4000) == std::nullopt);
    for (std::size_t i = token.size() - 64; i < token.size(); ++i) {
        CAPTURE(i);
        auto wrong = token;
        wrong[i] = wrong[i] == '0' ? '1' : '0';
        CHECK(verify(key, wrong, 4000) == std::nullopt);
    }
}

TEST_CASE("the expiry has to be a number, even with a correct signature") {
    for (std::string expiry : {"", "x", "5000x", " 5000", "+5000", "99999999999999999999999"}) {
        CAPTURE(expiry);
        std::string content = "ada." + expiry;
        CHECK(verify(key, content + "." + crypto::hmac(key, content), 10) == std::nullopt);
    }
}

TEST_CASE("text that isn't a token at all") {
    for (std::string text : {"", ".", "..", "...", "ada", "ada.5000", ".5000."}) {
        CAPTURE(text);
        CHECK(verify(key, text, 10) == std::nullopt);
    }
    CHECK_MESSAGE(verify(key, ".5000." + crypto::hmac(key, ".5000"), 10) == std::nullopt, "a badge without a name");
}

TEST_CASE("names that would confuse us are refused") {
    CHECK_THROWS_AS(sign(key, "", 5000), std::invalid_argument);
    CHECK_THROWS_AS(sign(key, "ada.9000", 5000), std::invalid_argument);
}

TEST_CASE("constant_time_equal compares correctly") {
    CHECK(constant_time_equal(std::string("abc"), std::string("abc")));
    CHECK(constant_time_equal(std::string(), std::string()));
    CHECK(!constant_time_equal(std::string("abc"), std::string("abd")));
    CHECK(!constant_time_equal(std::string("abc"), std::string("xbc")));
    CHECK_MESSAGE(!constant_time_equal(std::string("abc"), std::string("ab")), "different lengths");
    CHECK(!constant_time_equal(std::string(), std::string("a")));
    CHECK_MESSAGE(!constant_time_equal(std::string("\x01\x02"), std::string("\x02\x01")), "two differences must not cancel each other out");
}

TEST_CASE("constant_time_equal does the same work wherever the difference is") {
    int equal = looks("0123456789", "0123456789");
    CHECK(equal == 20);
    CHECK_MESSAGE(looks("x123456789", "0123456789") == equal, "a difference at the start is found faster: that can be measured");
    CHECK(looks("012345678x", "0123456789") == equal);
}
