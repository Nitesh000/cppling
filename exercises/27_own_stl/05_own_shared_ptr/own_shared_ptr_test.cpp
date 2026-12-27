#include "own_shared_ptr.hpp"

#include <doctest/doctest.h>

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <latch>
#include <new>
#include <stdexcept>
#include <string>
#include <thread>
#include <utility>
#include <vector>

namespace {
struct Animal {  // no virtual destructor, on purpose
    static inline std::atomic<int> alive{0};
    std::string name;
    explicit Animal(std::string n = "?") : name(std::move(n)) {
        if (name == "dragon") throw std::invalid_argument("dragons don't exist");
        ++alive;
    }
    Animal(const Animal&) = delete;
    ~Animal() { --alive; }
};

struct Dog : Animal {
    static inline int dogs = 0;
    Dog() : Animal("dog") { ++dogs; }
    ~Dog() { --dogs; }
};

// Counts its own allocations.
struct Counted {
    static inline int single = 0;
    static void* operator new(std::size_t n) {
        ++single;
        return ::operator new(n);
    }
    static void operator delete(void* p) { ::operator delete(p); }
    static void* operator new(std::size_t, void* place) { return place; }
    int x = 3;
};
}  // namespace

TEST_CASE("one owner") {
    {
        SharedPtr<Animal> a(new Animal("cat"));
        REQUIRE(a);
        CHECK(a->name == "cat");
        CHECK((*a).name == "cat");
        CHECK(a.use_count() == 1);
        CHECK(Animal::alive == 1);
    }
    CHECK(Animal::alive == 0);
    SharedPtr<Animal> empty;
    CHECK_FALSE(empty);
    CHECK(empty.use_count() == 0);
}

TEST_CASE("the last owner deletes the object") {
    SharedPtr<Animal> a(new Animal("cat"));
    REQUIRE(a);
    {
        SharedPtr<Animal> b = a;
        CHECK(b.get() == a.get());
        CHECK(a.use_count() == 2);
        a.reset();
        CHECK_FALSE(a);
        CHECK(b.use_count() == 1);
        CHECK(Animal::alive == 1);
    }
    CHECK(Animal::alive == 0);
}

TEST_CASE("moving doesn't change the count") {
    SharedPtr<Animal> a(new Animal("cat"));
    REQUIRE(a);
    SharedPtr<Animal> b = std::move(a);
    CHECK_FALSE(a);
    CHECK(a.use_count() == 0);
    CHECK(b.use_count() == 1);
    b.reset();
    CHECK(Animal::alive == 0);
}

TEST_CASE("assignment lets the old object go") {
    {
        SharedPtr<Animal> a(new Animal("cat")), b(new Animal("bird"));
        REQUIRE(a);
        REQUIRE(b);
        a = b;
        CHECK(Animal::alive == 1);
        CHECK(a->name == "bird");
        CHECK(a.use_count() == 2);
        const auto& same = a;
        a = same;
        CHECK(a.use_count() == 2);
        CHECK(a->name == "bird");
        a = SharedPtr<Animal>();
        CHECK(b.use_count() == 1);
    }
    CHECK(Animal::alive == 0);
}

TEST_CASE("the original type is remembered") {
    {
        SharedPtr<Animal> a(new Dog);
        REQUIRE(a);
        CHECK(Dog::dogs == 1);
    }
    CHECK_MESSAGE(Dog::dogs == 0, "the destructor of Dog didn't run. Who still knows the type of the object?");
    {
        SharedPtr<Dog> d(new Dog);
        SharedPtr<Animal> a = d;
        REQUIRE(a);
        CHECK(d.use_count() == 2);
        d.reset();
        CHECK(a->name == "dog");
    }
    CHECK(Dog::dogs == 0);
    CHECK(Animal::alive == 0);
}

TEST_CASE("a weak pointer watches, but doesn't own") {
    WeakPtr<Animal> w;
    CHECK(w.expired());
    CHECK_FALSE(w.lock());
    {
        SharedPtr<Animal> a(new Animal("cat"));
        REQUIRE(a);
        w = a;
        CHECK(a.use_count() == 1);
        CHECK_FALSE(w.expired());
        const auto locked = w.lock();
        REQUIRE(locked);
        CHECK(locked->name == "cat");
        CHECK(a.use_count() == 2);
    }
    CHECK_MESSAGE(Animal::alive == 0, "a weak pointer must not keep the object alive");
    CHECK(w.expired());
    CHECK_FALSE(w.lock());
    WeakPtr<Animal> copy = w;
    w = WeakPtr<Animal>();
    CHECK(copy.expired());
}

TEST_CASE("make_shared_own forwards its arguments and cleans up") {
    WeakPtr<Animal> w;
    {
        auto a = make_shared_own<Animal>("fish");
        REQUIRE(a);
        CHECK(a->name == "fish");
        w = a;
    }
    CHECK_MESSAGE(Animal::alive == 0, "the object is destroyed with the last owner, although its memory may stay a little longer");
    CHECK(w.expired());
    CHECK_THROWS_AS(make_shared_own<Animal>("dragon"), std::invalid_argument);
}

TEST_CASE("make_shared_own allocates once") {
    Counted::single = 0;
    auto c = make_shared_own<Counted>();
    REQUIRE(c);
    CHECK(c->x == 3);
    CHECK_MESSAGE(Counted::single == 0, "the object got an allocation of its own, instead of a place in the control block");
}

TEST_CASE("many threads share one object") {
    auto shared = make_shared_own<Animal>("cat");
    REQUIRE(shared);
    {
        std::vector<std::jthread> threads;
        for (int t = 0; t < 4; ++t)
            threads.emplace_back([shared] {
                for (int i = 0; i < 5000; ++i) {
                    SharedPtr<Animal> copy = shared;
                    WeakPtr<Animal> weak = copy;
                    copy.reset();
                    if (!weak.lock()) std::terminate();
                }
            });
    }
    CHECK(shared.use_count() == 1);
    shared.reset();
    CHECK(Animal::alive == 0);
}

TEST_CASE("lock and the last owner race") {
    for (int round = 0; round < 300; ++round) {
        auto shared = make_shared_own<Animal>("cat");
        REQUIRE(shared);
        WeakPtr<Animal> weak = shared;
        std::latch start(2);
        std::string seen;
        {
            std::jthread watcher([&] {
                start.arrive_and_wait();
                if (auto a = weak.lock()) seen = a->name;
            });
            start.arrive_and_wait();
            shared.reset();
        }
        REQUIRE((seen.empty() || seen == "cat"));
        REQUIRE(Animal::alive == 0);
        REQUIRE_FALSE(weak.lock());
    }
}
