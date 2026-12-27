#include "factory_registry.hpp"

#include "exporter.hpp"

#include <doctest/doctest.h>

#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace {

struct Animal {
    virtual ~Animal() = default;
    virtual std::string says() const = 0;
};
struct Dog : Animal {
    std::string says() const override { return "woof"; }
};
struct Cat : Animal {
    std::string says() const override { return "meow"; }
};

struct Holder {
    virtual ~Holder() = default;
    std::unique_ptr<int> value;
};
struct RealHolder : Holder {
    explicit RealHolder(std::unique_ptr<int> v) { value = std::move(v); }
};

std::string join(const std::vector<std::string>& v) {
    std::string out;
    for (auto& s : v) out += s + " ";
    return out;
}

template <class F>
std::string message_of(F f) {
    try {
        f();
    } catch (const std::out_of_range& e) {
        return e.what();
    }
    return "(no std::out_of_range)";
}

}  // namespace

TEST_CASE("a registry creates objects by name") {
    Registry<Animal> r;
    r.add<Dog>("dog");
    r.add<Cat>("cat");
    auto d = r.create("dog");
    auto c = r.create("cat");
    REQUIRE(d);
    REQUIRE(c);
    CHECK(d->says() == "woof");
    CHECK(c->says() == "meow");
    CHECK_MESSAGE(r.create("dog") != d, "every call creates a new object");
}

TEST_CASE("names are sorted") {
    Registry<Animal> r;
    CHECK(r.names().empty());
    r.add<Dog>("dog");
    r.add<Cat>("cat");
    CHECK(join(r.names()) == "cat dog ");
}

TEST_CASE("an unknown name tells which ones exist") {
    Registry<Animal> r;
    r.add<Dog>("dog");
    CHECK(message_of([&] { (void)r.create("Dog"); }) == R"(unknown name "Dog", known are: dog)");
    r.add<Cat>("cat");
    CHECK(message_of([&] { (void)r.create("cow"); }) == R"(unknown name "cow", known are: cat, dog)");
}

TEST_CASE("a name can't be taken twice") {
    Registry<Animal> r;
    r.add<Dog>("pet");
    CHECK_THROWS_AS(r.add<Cat>("pet"), std::logic_error);
    auto pet = r.create("pet");
    REQUIRE(pet);
    CHECK_MESSAGE(pet->says() == "woof", "the first class keeps the name");
}

TEST_CASE("arguments are passed on, also those that can only be moved") {
    Registry<Holder, std::unique_ptr<int>> r;
    r.add<RealHolder>("h");
    auto h = r.create("h", std::make_unique<int>(42));
    REQUIRE(h);
    REQUIRE(h->value);
    CHECK(*h->value == 42);
}

TEST_CASE("the program has one registry for each kind of thing") {
    CHECK_MESSAGE((&registry<Animal>() == &registry<Animal>()), "every call must return the same object");
}

TEST_CASE("the exporters signed themselves up before main") {
    auto& r = registry<Exporter, char>();
    CHECK(join(r.names()) == "csv text ");
    REQUIRE_NOTHROW(r.create("csv", ';'));
    auto e = r.create("csv", ';');
    REQUIRE(e);
    CHECK(e->row({"a", "b"}) == "a;b");
    CHECK(r.create("text", ' ')->row({"a", "b"}) == "[a][b]");
}
