#include "quorum_store.hpp"

#include <doctest/doctest.h>

#include <stdexcept>
#include <string>
#include <vector>

namespace {

std::string text(const std::expected<std::string, ReadError>& result) {
    if (result) return "value " + *result;
    return result.error() == ReadError::not_found ? "not found" : "no quorum";
}

}  // namespace

TEST_CASE("quorums that don't overlap are refused") {
    std::vector<Replica> replicas(3);
    CHECK_NOTHROW(QuorumStore(replicas, 2, 2));
    CHECK_NOTHROW(QuorumStore(replicas, 3, 1));
    CHECK_THROWS_AS(QuorumStore(replicas, 2, 1), std::invalid_argument);
    CHECK_THROWS_AS(QuorumStore(replicas, 1, 3), std::invalid_argument);  // two writes could miss each other
    CHECK_THROWS_AS(QuorumStore(replicas, 4, 2), std::invalid_argument);
    CHECK_THROWS_AS(QuorumStore(replicas, 2, 4), std::invalid_argument);
}

TEST_CASE("values can be stored, replaced and read") {
    std::vector<Replica> replicas(3);
    QuorumStore store(replicas, 2, 2);
    CHECK(text(store.get("k")) == "not found");
    CHECK(store.put("k", "one"));
    CHECK(text(store.get("k")) == "value one");
    CHECK(store.put("k", "two"));
    CHECK(text(store.get("k")) == "value two");
    CHECK(store.put("empty", ""));
    CHECK_MESSAGE(text(store.get("empty")) == "value ", "an empty text is a value, not a missing key");
}

TEST_CASE("one broken replica of three is no problem, two are") {
    std::vector<Replica> replicas(3);
    QuorumStore store(replicas, 2, 2);
    CHECK(store.put("k", "one"));
    replicas[0].up = false;
    CHECK(text(store.get("k")) == "value one");
    CHECK(store.put("k", "two"));
    replicas[1].up = false;
    CHECK(text(store.get("k")) == "no quorum");
    CHECK_FALSE_MESSAGE(store.put("k", "three"), "only one of three replicas could confirm this");
    replicas[1].up = true;
    CHECK_MESSAGE(text(store.get("k")) == "value two", "the refused write must not have left a value behind");
}

TEST_CASE("a write that isn't confirmed often enough reports a failure") {
    std::vector<Replica> replicas(5);
    QuorumStore store(replicas, 4, 2);
    CHECK(store.put("k", "one"));
    replicas[0].up = replicas[1].up = false;
    CHECK(text(store.get("k")) == "value one");
    CHECK_FALSE_MESSAGE(store.put("k", "two"), "3 replicas confirmed, but W is 4");
}

TEST_CASE("a replica that missed a write doesn't confuse readers") {
    std::vector<Replica> replicas(3);
    QuorumStore store(replicas, 2, 2);
    CHECK(store.put("k", "old"));
    replicas[0].up = false;
    CHECK(store.put("k", "new"));
    replicas[0].up = true;
    replicas[2].up = false;
    CHECK_MESSAGE(text(store.get("k")) == "value new", "replica 0 has version 1 and replica 1 has version 2");
}

TEST_CASE("reading repairs old copies") {
    std::vector<Replica> replicas(3);
    QuorumStore store(replicas, 2, 2);
    CHECK(store.put("k", "old"));
    replicas[0].up = false;
    CHECK(store.put("k", "new"));
    replicas[0].up = true;
    CHECK(text(store.get("k")) == "value new");
    const auto copy = replicas[0].read("k");
    REQUIRE(copy);
    CHECK_MESSAGE(copy->value.value_or("(deleted)") == "new", "replica 0 was back during the read, so it should have been repaired");
}

TEST_CASE("healthy replicas are not written to when reading") {
    std::vector<Replica> replicas(3);
    QuorumStore store(replicas, 2, 2);
    CHECK(store.put("k", "v"));
    for (auto& replica : replicas) replica.writes = 0;
    CHECK(text(store.get("k")) == "value v");
    CHECK(text(store.get("unknown")) == "not found");
    int writes = 0;
    for (auto& replica : replicas) writes += replica.writes;
    CHECK_MESSAGE(writes == 0, "all copies were equal, so there was nothing to repair");
}

TEST_CASE("a deleted key doesn't come back from the dead") {
    std::vector<Replica> replicas(3);
    QuorumStore store(replicas, 2, 2);
    CHECK(store.put("k", "v"));
    replicas[0].up = false;
    CHECK(store.erase("k"));
    CHECK(text(store.get("k")) == "not found");
    replicas[0].up = true;  // it still has the value
    CHECK(text(store.get("k")) == "not found");
    replicas[1].up = false;
    CHECK_MESSAGE(text(store.get("k")) == "not found", "the deletion should have been repaired on replica 0 as well");
    replicas[2].up = false;
    const auto copy = replicas[0].read("k");
    REQUIRE(copy);
    CHECK_FALSE_MESSAGE(copy->value.has_value(), "replica 0 should have the tombstone");
    replicas[1].up = replicas[2].up = true;
    CHECK(store.put("k", "again"));
    CHECK(text(store.get("k")) == "value again");
}
