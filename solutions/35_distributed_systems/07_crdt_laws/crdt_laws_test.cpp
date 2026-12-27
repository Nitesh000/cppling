// crdt_laws: solution
#include "crdt.hpp"

#include <doctest/doctest.h>

#include <set>
#include <string>

// The laws are the same for all types, so they are written once. `merged`
// takes its first argument by value: that copy is what gets changed.
template <class T>
T merged(T a, const T& b) {
    a.merge(b);
    return a;
}

// Checks all three laws. `look` turns a copy into something comparable.
template <class T, class Look>
void check_laws(const T& a, const T& b, const T& c, Look look) {
    CHECK(look(merged(a, b)) == look(merged(b, a)));
    CHECK(look(merged(merged(a, b), c)) == look(merged(a, merged(b, c))));
    CHECK(look(merged(merged(a, b), b)) == look(merged(a, b)));
    CHECK(look(merged(a, a)) == look(a));
}
// Professionals often go further and let a property-based testing library (such
// as RapidCheck) invent thousands of histories, then check the laws on each.

TEST_CASE("a counter counts") {
    GrowCounter c;
    c.add("phone");
    c.add("phone", 2);
    CHECK(c.value() == 3);
}

TEST_CASE("a grow counter keeps every device's counts, and counts nothing twice") {
    GrowCounter a, b, c;
    a.add("phone", 3);
    b.add("laptop", 4);
    c.merge(a);
    c.add("tablet", 1);
    // Laws alone aren't enough: "merge does nothing useful" could satisfy
    // them. So check the expected value as well.
    CHECK(merged(a, b).value() == 7);
    CHECK(merged(merged(a, b), c).value() == 8);
    check_laws(a, b, c, [](const GrowCounter& x) { return x.value(); });
}

TEST_CASE("an old copy doesn't turn a counter back") {
    GrowCounter a;
    a.add("phone", 1);
    const GrowCounter old = a;
    a.add("phone", 5);
    CHECK(merged(a, old).value() == 6);
    CHECK(merged(old, a).value() == 6);
}

TEST_CASE("a counter goes up and down on several devices") {
    Counter a, b, c;
    a.add("phone", 10);
    a.add("phone", -3);
    b.add("laptop", -20);
    c.add("tablet", 1);
    CHECK(a.value() == 7);
    CHECK(merged(a, b).value() == -13);
    check_laws(a, b, c, [](const Counter& x) { return x.value(); });
}

TEST_CASE("the last writer wins, in whatever order the news arrives") {
    Register a, b, c;
    a.set("first", 1, "phone");
    b.set("second", 2, "laptop");
    c.set("third", 3, "alarm clock");
    CHECK(merged(a, b).value() == "second");
    CHECK(merged(merged(c, b), a).value() == "third");
    check_laws(a, b, c, [](const Register& x) { return x.value(); });
}

TEST_CASE("everybody agrees on the winner if two devices write at the same time") {
    Register a, b;
    a.set("from a", 5, "a");
    b.set("from b", 5, "b");
    CHECK(merged(a, b).value() == "from b");
    CHECK(merged(b, a).value() == "from b");
}

TEST_CASE("sets merge what was added, and removing works after a merge") {
    ItemSet a, b, c;
    a.add("milk", "phone");
    b.add("bread", "laptop");
    c.add("milk", "tablet");
    CHECK(merged(a, b).items() == std::set<std::string>{"bread", "milk"});
    check_laws(a, b, c, [](const ItemSet& x) { return x.items(); });

    ItemSet all = merged(merged(a, b), c);
    all.remove("milk");
    CHECK_FALSE(all.contains("milk"));
    // The old copies still have milk. Merging them must not bring it back.
    CHECK_FALSE(merged(all, a).contains("milk"));
    CHECK_FALSE(merged(c, all).contains("milk"));
}

TEST_CASE("adding wins over removing at the same time") {
    ItemSet phone;
    phone.add("milk", "phone");
    ItemSet laptop = phone;
    phone.remove("milk");
    laptop.add("milk", "laptop");
    CHECK(merged(phone, laptop).contains("milk"));
    CHECK(merged(laptop, phone).contains("milk"));
}

TEST_CASE("an item can be added again after it was removed") {
    ItemSet set;
    set.add("milk", "phone");
    const ItemSet old = set;
    set.remove("milk");
    set.add("milk", "phone");
    CHECK(merged(old, set).contains("milk"));
}

TEST_CASE("a device that lost its data goes on with new marks after a merge") {
    ItemSet backup;
    backup.add("milk", "phone");
    backup.remove("milk");
    ItemSet phone;  // reinstalled
    phone.merge(backup);
    phone.add("tea", "phone");
    CHECK(merged(phone, backup).contains("tea"));
}
