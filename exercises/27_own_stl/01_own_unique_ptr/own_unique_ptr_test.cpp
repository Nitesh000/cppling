#include "own_unique_ptr.hpp"

#include <doctest/doctest.h>

#include <string>
#include <type_traits>
#include <utility>
#include <vector>

namespace {
struct Base {
    static inline int alive = 0;
    Base() { ++alive; }
    Base(const Base&) = delete;
    virtual ~Base() { --alive; }
    virtual int id() const { return 1; }
};
struct Derived : Base {
    int id() const override { return 2; }
};

std::vector<std::string> closed;
struct Closer {
    std::string prefix;
    void operator()(std::string* s) const {
        closed.push_back(prefix + *s);
        delete s;
    }
};
}  // namespace

TEST_CASE("the object lives as long as its owner") {
    {
        UniquePtr<Base> p(new Base);
        CHECK(Base::alive == 1);
        CHECK(p->id() == 1);
        CHECK(p);
        UniquePtr<Base> empty;
        CHECK_FALSE(empty);
        CHECK(empty.get() == nullptr);
    }
    CHECK(Base::alive == 0);
}

TEST_CASE("moving hands the object over") {
    {
        UniquePtr<Base> a(new Base);
        Base* object = a.get();
        UniquePtr<Base> b = std::move(a);
        CHECK(b.get() == object);
        CHECK_MESSAGE(a.get() == nullptr, "two owners would delete the object twice");
        UniquePtr<Base> c(new Base);
        CHECK(Base::alive == 2);
        c = std::move(b);
        CHECK_MESSAGE(Base::alive == 1, "the object that c owned before should be deleted");
        CHECK(c.get() == object);
        CHECK(b.get() == nullptr);
    }
    CHECK(Base::alive == 0);
}

TEST_CASE("moving a pointer to itself changes nothing") {
    {
        UniquePtr<Base> a(new Base);
        auto& same = a;
        a = std::move(same);
        CHECK(a.get() != nullptr);
        CHECK(Base::alive == 1);
    }
    CHECK(Base::alive == 0);
}

TEST_CASE("it can move but not be copied") {
    CHECK_FALSE(std::is_copy_constructible_v<UniquePtr<int>>);
    CHECK_FALSE(std::is_copy_assignable_v<UniquePtr<int>>);
    CHECK(std::is_nothrow_move_constructible_v<UniquePtr<int>>);
    CHECK(std::is_nothrow_move_assignable_v<UniquePtr<int>>);
}

TEST_CASE("a pointer to Derived becomes a pointer to Base") {
    {
        UniquePtr<Derived> d(new Derived);
        UniquePtr<Base> b = std::move(d);
        REQUIRE(b.get() != nullptr);
        CHECK(b->id() == 2);
        CHECK(d.get() == nullptr);
        b = make_own<Derived>();
        CHECK(Base::alive == 1);
    }
    CHECK(Base::alive == 0);
    CHECK_FALSE_MESSAGE((std::is_convertible_v<UniquePtr<Base>, UniquePtr<Derived>>), "not every Base is a Derived");
}

TEST_CASE("release gives the object up, reset replaces it") {
    UniquePtr<Base> p(new Base);
    Base* object = p.get();
    Base* released = p.release();
    REQUIRE(released == object);
    CHECK(p.get() == nullptr);
    CHECK_MESSAGE(Base::alive == 1, "release must not delete");
    delete object;

    p.reset(new Derived);
    CHECK(Base::alive == 1);
    REQUIRE(p);
    CHECK(p->id() == 2);
    p.reset(new Base);
    CHECK(Base::alive == 1);
    p.reset();
    CHECK(Base::alive == 0);
    CHECK_FALSE(p);
    p.reset();
}

TEST_CASE("the deleter is called once per object, and never for nullptr") {
    closed.clear();
    {
        UniquePtr<std::string, Closer> a(new std::string("log"), Closer{"closed "});
        UniquePtr<std::string, Closer> b = std::move(a);
        CHECK_MESSAGE(b.get_deleter().prefix == "closed ", "the deleter has to move along with the object");
        UniquePtr<std::string, Closer> c(new std::string("data"), Closer{"saved "});
        c = std::move(b);
        CHECK(closed == std::vector<std::string>{"saved data"});
    }
    CHECK(closed == std::vector<std::string>{"saved data", "closed log"});
}

TEST_CASE("a deleter without members takes no space") {
    CHECK(sizeof(UniquePtr<int>) == sizeof(int*));
    CHECK(sizeof(UniquePtr<std::string, Closer>) == sizeof(std::string*) + sizeof(std::string));
}

namespace {
struct Node {
    static inline UniquePtr<Node>* owner = nullptr;
    static inline Node* seen = nullptr;
    int number;
    explicit Node(int n) : number(n) {}
    ~Node() {
        if (number == 1) seen = owner->get();
    }
};
}  // namespace

TEST_CASE("while the old object dies, the new one is already there") {
    UniquePtr<Node> p(new Node(1));
    Node::owner = &p;
    auto* second = new Node(2);
    p.reset(second);
    CHECK_MESSAGE(Node::seen == second, "the destructor of the old object looked at the UniquePtr and found the wrong pointer");
}
