// contract_tests: One test suite, many implementations
//
// An interface is a promise, and every class behind it must keep the promise.
// Do you have to write the same tests again for each implementation? No: write
// them once, against the interface, and run them for all.
//
//     void check_door(Door& door) {            // knows only the interface
//         door.open();
//         CHECK(door.is_open());
//     }
//     TEST_CASE("wooden door") { WoodenDoor d; check_door(d); }
//     TEST_CASE("glass door")  { GlassDoor d;  check_door(d); }
//
// Teams do this for databases, caches and file systems: a fast fake for daily
// tests and the real thing must behave the same. It is called a contract test.
//
// YOUR TASK: extend check_store until it covers the whole contract that is
// written above the class Store in store.hpp (read it). Both implementations are
// right, so your tests must pass for them. Then cppling plants one bug after the
// other, some in MapStore and some in LogStore, and your tests must notice each.
//   - The store is empty when check_store begins.
//   - CHECK(a == b) goes on after a failure, REQUIRE(a == b) stops the test.
//
// Check it:  ./cppling check contract_tests
// Stuck?     ./cppling hint contract_tests

#include <doctest/doctest.h>

#include <optional>
#include <string>

#include "store.hpp"

namespace {

void check_store(Store& store) {
    store.set("ada", "maths");
    CHECK(store.get("ada") == "maths");

    // TODO: more checks. What does the contract say about unknown keys, about
    // replacing, removing, counting?
}

}  // namespace

TEST_CASE("MapStore keeps the contract") {
    MapStore store;
    check_store(store);
}

// TODO: LogStore has to keep it too
