// contract_tests: solution

#include <doctest/doctest.h>

#include <optional>
#include <string>

#include "store.hpp"

namespace {

void check_store(Store& store) {
    // Go through the contract sentence by sentence. The comparison of an
    // optional with a text is false if the optional is empty, so there is no
    // need to unpack it.
    CHECK(store.size() == 0);
    CHECK(store.get("ada") == std::nullopt);
    CHECK_FALSE(store.remove("ada"));
    CHECK(store.size() == 0);

    store.set("ada", "maths");
    store.set("bob", "music");
    CHECK(store.get("ada") == "maths");
    CHECK(store.get("bob") == "music");
    CHECK(store.size() == 2);

    // Replacing: the new value counts, and the number of keys stays.
    store.set("ada", "logic");
    CHECK(store.get("ada") == "logic");
    CHECK(store.size() == 2);

    // An empty value is a value. "Empty" and "not there" are easily mixed up.
    store.set("bob", "");
    CHECK(store.get("bob") == "");
    CHECK(store.size() == 2);

    // Removing: check the answer, the effect, the neighbours, and doing it twice.
    CHECK(store.remove("ada"));
    CHECK(store.get("ada") == std::nullopt);
    CHECK(store.get("bob") == "");
    CHECK(store.size() == 1);
    CHECK_FALSE(store.remove("ada"));
    CHECK(store.size() == 1);

    // A removed key can come back, and removing a key with an empty value works.
    store.set("ada", "again");
    CHECK(store.get("ada") == "again");
    CHECK(store.size() == 2);
    CHECK(store.remove("bob"));
    CHECK(store.size() == 1);
}

}  // namespace

// Making the store here, not in check_store, keeps the suite free of any
// knowledge about the implementations. doctest's TEST_CASE_TEMPLATE and
// GoogleTest's parameterised tests offer the same idea built in.
TEST_CASE("MapStore keeps the contract") {
    MapStore store;
    check_store(store);
}

TEST_CASE("LogStore keeps the contract") {
    LogStore store;
    check_store(store);
}
