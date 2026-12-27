// json_mapping: Your structs, as JSON
//
// Picking out every field by hand gets boring. The library can convert your own
// types if it finds two functions next to them, in the same namespace:
//
//     struct Pet { std::string name; int age = 0; };
//
//     void to_json(nlohmann::json& j, const Pet& p) { j = {{"name", p.name}, {"age", p.age}}; }
//     void from_json(const nlohmann::json& j, Pet& p) { j.at("name").get_to(p.name); ... }
//
//     nlohmann::json j = pet;  auto pet = j.get<Pet>();  std::vector<Pet> works too
//
// A macro writes both for you. ..._WITH_DEFAULT keeps the struct's default for
// every key that is missing:
//
//     NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(Pet, name, age)
//
// YOUR TASK: write save and load for Settings, with any mix of the two ways.
// - The keys are called like the members. Missing keys keep their default, and
//   unknown keys are ignored (so old and new versions understand each other).
// - theme is one of the texts "system", "light", "dark". Another text is an
//   error: std::invalid_argument.
// - font is left out of the JSON when it is empty.
// - volume must be 0 to 10, or std::invalid_argument.
// Wrong types may throw the library's own exceptions.
//
// Check it:  ./cppling check json_mapping
// Stuck?     ./cppling hint json_mapping
#pragma once

#include <nlohmann/json.hpp>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

enum class Theme { system, light, dark };

struct Window {
    int width = 800;
    int height = 600;
    bool operator==(const Window&) const = default;
};

struct Settings {
    Theme theme = Theme::system;
    int volume = 5;
    std::optional<std::string> font;
    std::vector<Window> windows;
    bool operator==(const Settings&) const = default;
};

inline std::string save(const Settings& settings) {
    // TODO
    (void)settings;
    return "{}";
}

inline Settings load(const std::string& text) {
    // TODO
    (void)text;
    return {};
}
