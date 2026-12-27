#include "consistent_hashing.hpp"

#include <doctest/doctest.h>

#include <map>
#include <string>
#include <vector>

namespace {

constexpr int key_count = 10'000;

std::string key(int i) { return "user:" + std::to_string(i); }

ServerMap cluster(int size) {
    ServerMap servers;
    for (int i = 0; i < size; ++i) servers.add("cache-" + std::to_string(i));
    return servers;
}

std::vector<std::string> owners(const ServerMap& servers) {
    std::vector<std::string> out;
    for (int i = 0; i < key_count; ++i) out.push_back(servers.owner(key(i)));
    return out;
}

}  // namespace

TEST_CASE("a single server owns everything, and no server owns nothing") {
    ServerMap servers;
    CHECK(servers.owner("x") == "");
    servers.add("only");
    CHECK(servers.owner("x") == "only");
    CHECK(servers.owner("") == "only");
    servers.remove("only");
    CHECK(servers.owner("x") == "");
}

TEST_CASE("the load is spread evenly") {
    const auto servers = cluster(10);
    std::map<std::string, int> load;
    for (const auto& owner : owners(servers)) ++load[owner];
    REQUIRE_MESSAGE(load.size() == 10, "every server should get some keys");
    for (const auto& [server, count] : load) {
        CAPTURE(server);
        CHECK_MESSAGE(count > 600, "the fair share is 1000 keys, this server has only " << count);
        CHECK_MESSAGE(count < 1400, "the fair share is 1000 keys, this server has " << count);
    }
}

TEST_CASE("adding a server moves only the keys that the new server takes over") {
    auto servers = cluster(10);
    const auto before = owners(servers);
    servers.add("cache-new");
    const auto after = owners(servers);
    int moved = 0, needless = 0;
    for (int i = 0; i < key_count; ++i) {
        if (before[i] == after[i]) continue;
        ++moved;
        if (after[i] != "cache-new") ++needless;
    }
    CHECK_MESSAGE(needless == 0, needless << " of " << key_count << " keys moved from one old server to another old server. That helps nobody");
    CHECK_MESSAGE(moved < 1500, moved << " of " << key_count << " keys moved. The new server's share is about 900");
    CHECK_MESSAGE(moved > 500, "the new server got only " << moved << " keys. Its share is about 900");
}

TEST_CASE("removing a server moves only its own keys") {
    auto servers = cluster(10);
    const auto before = owners(servers);
    servers.remove("cache-3");
    const auto after = owners(servers);
    int needless = 0;
    std::map<std::string, int> heirs;
    for (int i = 0; i < key_count; ++i) {
        CHECK_FALSE(after[i] == "cache-3");
        if (before[i] == "cache-3")
            ++heirs[after[i]];
        else if (before[i] != after[i])
            ++needless;
    }
    CHECK_MESSAGE(needless == 0, needless << " keys moved although their server is still there");
    CHECK_MESSAGE(heirs.size() >= 7, "the keys of a removed server should be shared by the others, not all fall on " << heirs.size() << " of them");
}

TEST_CASE("everybody computes the same owners") {
    ServerMap a, b;
    for (const auto* name : {"x", "y", "z"}) a.add(name);
    for (const auto* name : {"z", "x", "gone", "y", "x"}) b.add(name);
    b.remove("gone");
    b.remove("never there");
    CHECK_MESSAGE(owners(a) == owners(b), "the same servers in another order must give the same result");
    a.add("w");
    a.remove("w");
    CHECK_MESSAGE(owners(a) == owners(b), "adding and removing a server must leave no traces");
}
