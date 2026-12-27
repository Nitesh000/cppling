// json_mapping: solution
#pragma once

#include <nlohmann/json.hpp>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

enum class Theme { system, light, dark };

// The library has a macro for enums as well, NLOHMANN_JSON_SERIALIZE_ENUM. But
// it turns unknown texts silently into the first value. A typo in a settings
// file should be reported, so we write these two by hand.
inline void to_json(nlohmann::json& j, Theme t) {
    switch (t) {
        case Theme::system: j = "system"; break;
        case Theme::light: j = "light"; break;
        case Theme::dark: j = "dark"; break;
    }
}

inline void from_json(const nlohmann::json& j, Theme& t) {
    const auto text = j.get<std::string>();
    if (text == "system") t = Theme::system;
    else if (text == "light") t = Theme::light;
    else if (text == "dark") t = Theme::dark;
    else throw std::invalid_argument("unknown theme '" + text + "'");
}

struct Window {
    int width = 800;
    int height = 600;
    bool operator==(const Window&) const = default;
};
// A plain struct: the macro does everything we need.
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(Window, width, height)

struct Settings {
    Theme theme = Theme::system;
    int volume = 5;
    std::optional<std::string> font;
    std::vector<Window> windows;
    bool operator==(const Settings&) const = default;
};

// Settings has special rules, so it gets functions of its own. The members with
// types we taught the library (Theme, Window, vector<Window>) just work.
inline void to_json(nlohmann::json& j, const Settings& s) {
    j = {{"theme", s.theme}, {"volume", s.volume}, {"windows", s.windows}};
    if (s.font) j["font"] = *s.font;
}

inline void from_json(const nlohmann::json& j, Settings& s) {
    // The defaults have one home: the struct. We don't repeat them here.
    s.theme = j.value("theme", s.theme);
    s.volume = j.value("volume", s.volume);
    s.windows = j.value("windows", s.windows);
    if (auto font = j.find("font"); font != j.end()) s.font = font->get<std::string>();
    // Check at the border. Code behind it can rely on a sensible volume.
    if (s.volume < 0 || s.volume > 10) throw std::invalid_argument("volume must be 0 to 10");
}

inline std::string save(const Settings& settings) { return nlohmann::json(settings).dump(2); }

inline Settings load(const std::string& text) { return nlohmann::json::parse(text).get<Settings>(); }
