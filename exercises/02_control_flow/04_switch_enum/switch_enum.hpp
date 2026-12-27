// switch_enum: A new light
//
// An `enum class` is a type with a short list of allowed values. It beats plain
// numbers or text, because typing mistakes don't compile:
//
//     enum class Size { small, medium, large };
//     Size cup{Size::medium};
//
// A `switch` picks the case that matches a value. It works for enums, whole
// numbers and single characters, not for std::string:
//
//     switch (cup) {
//         case Size::small:  return 200;
//         case Size::medium: return 300;
//         case Size::large:  return 400;
//     }
//
// Together they have a superpower: the compiler knows all values of the enum, and
// tells you when a switch forgets one. In this exercise that is an error.
//
// YOUR TASK: the city adds traffic lights that flash yellow at night. The value
// `flashing` is in the enum already, but the functions don't know it yet.
//   - action: a flashing light means "look around"
//   - seconds: it shows for 1 second
//   - next: a flashing light stays flashing
// Don't add a `default:`. It would silence the compiler the next time the enum
// grows.
//
// Check it:  ./cppling check switch_enum
// Stuck?     ./cppling hint switch_enum

#pragma once

#include <string>

enum class Light { red, green, yellow, flashing };

// What should a driver do?
inline std::string action(Light light) {
    switch (light) {
        case Light::red: return "stop";
        case Light::green: return "go";
        case Light::yellow: return "slow down";
    }
    return "";
}

// How long does the light stay like this?
inline int seconds(Light light) {
    switch (light) {
        // Two cases can share their code.
        case Light::red:
        case Light::green: return 30;
        case Light::yellow: return 3;
    }
    return 0;
}

// Which light comes next?
inline Light next(Light light) {
    switch (light) {
        case Light::red: return Light::green;
        case Light::green: return Light::yellow;
        case Light::yellow: return Light::red;
    }
    return Light::red;
}
