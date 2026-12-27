#include "placement_new.hpp"

#include <doctest/doctest.h>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace {
std::vector<std::string> events;

struct Noisy {
    std::string name;
    explicit Noisy(std::string n) : name(std::move(n)) {
        if (name == "bad") throw std::runtime_error("no such name");
        events.push_back("+" + name);
    }
    Noisy(const Noisy&) = delete;
    ~Noisy() { events.push_back("-" + name); }
};
using Events = std::vector<std::string>;
}  // namespace

TEST_CASE("elements are created in place and can be used") {
    StaticVector<std::string, 3> v;
    CHECK(v.size() == 0);
    auto& first = v.emplace_back("a text that is too long for the small string buffer");
    CHECK(&first == &v[0]);
    v.emplace_back(3, 'x');
    CHECK(v.size() == 2);
    CHECK(v[1] == "xxx");
    std::string all;
    for (auto& s : v) all += s.substr(0, 3) + ";";
    CHECK(all == "a t;xxx;");
}

TEST_CASE("an empty vector creates no elements") {
    events.clear();
    {
        StaticVector<Noisy, 8> v;  // doesn't compile if your memory is an array of T: Noisy has no default constructor
        CHECK(events.empty());
        v.emplace_back("one");
        CHECK(events == Events{"+one"});
    }
    CHECK(events == Events{"+one", "-one"});
}

TEST_CASE("elements are destroyed from last to first") {
    events.clear();
    {
        StaticVector<Noisy, 4> v;
        v.emplace_back("a");
        v.emplace_back("b");
        v.emplace_back("c");
        events.clear();
        v.pop_back();
        CHECK(events == Events{"-c"});
        CHECK(v.size() == 2);
        v.clear();
        CHECK(events == Events{"-c", "-b", "-a"});
        CHECK(v.size() == 0);
        v.emplace_back("d");
        CHECK(v[0].name == "d");
        v.emplace_back("e");
        events.clear();
    }
    CHECK_MESSAGE((events == Events{"-e", "-d"}), "the destructor of the vector has to destroy what is left");
}

TEST_CASE("a full vector refuses more") {
    StaticVector<std::unique_ptr<int>, 2> v;
    v.emplace_back(std::make_unique<int>(1));
    v.emplace_back(new int(2));
    CHECK_THROWS_AS(v.emplace_back(nullptr), std::length_error);
    CHECK(v.size() == 2);
    CHECK(*v[1] == 2);
}

TEST_CASE("a constructor that throws leaves the vector as it was") {
    events.clear();
    {
        StaticVector<Noisy, 4> v;
        v.emplace_back("good");
        CHECK_THROWS_AS(v.emplace_back("bad"), std::runtime_error);
        CHECK(v.size() == 1);
    }
    CHECK(events == Events{"+good", "-good"});
}

TEST_CASE("arguments are forwarded, not copied") {
    StaticVector<std::string, 1> v;
    std::string text(100, 'y');
    const char* characters = text.data();
    v.emplace_back(std::move(text));
    CHECK_MESSAGE(v[0].data() == characters, "a moved string keeps its heap memory. Was it copied instead?");
}

TEST_CASE("the memory is inside the object, big enough and aligned") {
    struct alignas(64) Wide {
        char c = 0;
    };
    CHECK(alignof(StaticVector<Wide, 2>) == 64);
    CHECK(alignof(StaticVector<double, 2>) == alignof(double));
    CHECK(sizeof(StaticVector<double, 10>) >= 10 * sizeof(double));
    CHECK(sizeof(StaticVector<double, 10>) <= 12 * sizeof(double));
    struct {
        char shift = 0;
        StaticVector<Wide, 2> v;
    } s;
    s.v.emplace_back();
    CHECK(reinterpret_cast<std::uintptr_t>(&s.v[0]) % 64 == 0);
}
