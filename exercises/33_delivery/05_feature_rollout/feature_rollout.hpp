// feature_rollout: Delivered is not released
//
// A new version goes to all servers, but the new feature in it is still off. A
// FEATURE FLAG decides while the program runs who sees it: first your own team, then
// 1 % of the users, then 10 %, then everybody. If something breaks, you switch the
// flag off. That takes seconds, a new deployment takes minutes.
//
// How do you choose 10 % of the users? Not with a random number: then the feature
// would come and go with each click. Instead calculate a HASH of the user, which is
// always the same:
//
//     bucket = hash("new-cart" + "/" + "ada") % 100        0 ... 99
//     on     = bucket < percent
//
//     percent = 10   |##........|      going from 10 to 20 only adds users,
//     percent = 20   |####......|      nobody loses the feature
//
// The name of the flag is part of the hash. Otherwise the same unlucky 10 % would
// get every experiment first.
//
// The hash has to give the same result on every server, today and in ten years.
// std::hash doesn't promise that. FNV-1a is a simple one that does:
//
//     h = 14695981039346656037      (64 bits, unsigned)
//     for each byte b:   h = (h xor b) * 1099511628211
//
// YOUR TASK:
//   fnv1a(text), bucket(flag, user)   as above
//   Flags::enabled(flag, user), the first rule that fits decides:
//     - an unknown flag is off
//     - killed: off for everybody, even for the lists below
//     - the user is in `deny`: off
//     - the user is in `allow`: on
//     - `countries` isn't empty, and the user's country isn't in it: off
//     - otherwise the percentage
//   Flags::update(flags)   replaces all flags at once. enabled is called by many
//     threads meanwhile, and must see either the old or the new state, never a
//     mix. A flag with a percentage outside of 0 to 100 throws
//     std::invalid_argument, and then nothing changes
//
// Check it:  ./cppling check feature_rollout
// Stuck?     ./cppling hint feature_rollout

#pragma once

#include <cstdint>
#include <map>
#include <memory>
#include <mutex>
#include <set>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>

struct User {
    std::string id;
    std::string country;
};

struct Flag {
    int percent = 0;
    bool killed = false;
    std::set<std::string> allow = {}, deny = {};  // ids of users
    std::set<std::string> countries = {};
};

using FlagMap = std::map<std::string, Flag>;

inline std::uint64_t fnv1a(std::string_view text) {
    // TODO
    return 0;
}

inline int bucket(std::string_view flag, std::string_view user) {
    // TODO
    return 0;
}

class Flags {
public:
    void update(FlagMap flags) {
        // TODO
    }

    bool enabled(const std::string& flag, const User& user) const {
        // TODO
        return false;
    }

private:
    // TODO
};
