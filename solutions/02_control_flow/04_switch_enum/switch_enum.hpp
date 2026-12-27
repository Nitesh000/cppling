// switch_enum: solution

#pragma once

#include <string>

enum class Light { red, green, yellow, flashing };

inline std::string action(Light light) {
    switch (light) {
        case Light::red: return "stop";
        case Light::green: return "go";
        case Light::yellow: return "slow down";
        case Light::flashing: return "look around";
    }
    // Why is this line needed, when all cases return? An enum can be forced to
    // hold another number with a static_cast, so the compiler wants an answer
    // for that too. Since C++23 you can also write std::unreachable() here, if
    // you are sure.
    return "";
}

inline int seconds(Light light) {
    switch (light) {
        case Light::red:
        case Light::green: return 30;
        case Light::yellow: return 3;
        case Light::flashing: return 1;
    }
    return 0;
}

inline Light next(Light light) {
    switch (light) {
        case Light::red: return Light::green;
        case Light::green: return Light::yellow;
        case Light::yellow: return Light::red;
        case Light::flashing: return Light::flashing;
    }
    return Light::red;
}

// The warning is called -Wswitch, and it is part of -Wall. This exercise turns it
// into an error with -Werror=switch, and so do many companies: in a program with
// a hundred switches, the compiler finds every place a new value touches.
