// semver_changelog: solution

#pragma once

#include <algorithm>
#include <compare>
#include <cstddef>
#include <optional>
#include <regex>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

struct Version {
    long major = 0, minor = 0, patch = 0;
    std::vector<std::string> pre;  // {"rc", "1"}

    std::string text() const {
        std::string s = std::to_string(major) + "." + std::to_string(minor) + "." + std::to_string(patch);
        for (std::size_t i = 0; i < pre.size(); ++i) s += (i ? "." : "-") + pre[i];
        return s;
    }
};

inline std::optional<Version> parse(const std::string& text) {
    // One regular expression says all the rules. {0,17} keeps the numbers small
    // enough for a long, so std::stol can't throw.
    static const std::regex re(
        R"((0|[1-9]\d{0,17})\.(0|[1-9]\d{0,17})\.(0|[1-9]\d{0,17}))"
        R"((?:-((?:0|[1-9]\d*|\d*[a-zA-Z-][0-9a-zA-Z-]*)(?:\.(?:0|[1-9]\d*|\d*[a-zA-Z-][0-9a-zA-Z-]*))*))?)");
    std::smatch m;
    if (!std::regex_match(text, m, re)) return std::nullopt;
    Version v{std::stol(m[1]), std::stol(m[2]), std::stol(m[3]), {}};
    std::istringstream parts(m[4]);
    for (std::string p; std::getline(parts, p, '.');) v.pre.push_back(p);
    return v;
}

inline std::strong_ordering compare_part(const std::string& a, const std::string& b) {
    auto is_number = [](const std::string& s) { return s.find_first_not_of("0123456789") == std::string::npos; };
    const bool na = is_number(a), nb = is_number(b);
    if (na != nb) return na ? std::strong_ordering::less : std::strong_ordering::greater;
    // No leading zeros, so a longer number is a bigger one. No conversion, no
    // overflow, whatever the length.
    if (na)
        if (auto c = a.size() <=> b.size(); c != 0) return c;
    return a <=> b;
}

inline std::strong_ordering operator<=>(const Version& a, const Version& b) {
    if (auto c = a.major <=> b.major; c != 0) return c;
    if (auto c = a.minor <=> b.minor; c != 0) return c;
    if (auto c = a.patch <=> b.patch; c != 0) return c;
    // The surprising rule: having no pre-release makes it greater.
    if (a.pre.empty() || b.pre.empty()) return a.pre.empty() <=> b.pre.empty();
    for (std::size_t i = 0; i < std::min(a.pre.size(), b.pre.size()); ++i)
        if (auto c = compare_part(a.pre[i], b.pre[i]); c != 0) return c;
    return a.pre.size() <=> b.pre.size();
}
inline bool operator==(const Version& a, const Version& b) { return (a <=> b) == 0; }

struct Release {
    Version version;
    std::string changelog;
};

inline std::optional<Release> release(const Version& current, const std::vector<std::string>& commits) {
    static const std::regex form(R"(([a-z]+)(?:\(([^)]+)\))?(!)?: (.*\S.*))");
    std::vector<std::string> breaking, features, fixes;
    for (auto& c : commits) {
        std::smatch m;
        if (!std::regex_match(c, m, form)) continue;
        const std::string type = m[1];
        const std::string entry = (m[2].matched ? m[2].str() + ": " : "") + m[4].str();
        if (m[3].matched) breaking.push_back(entry);
        else if (type == "feat") features.push_back(entry);
        else if (type == "fix" || type == "perf") fixes.push_back(entry);
    }
    if (breaking.empty() && features.empty() && fixes.empty()) return std::nullopt;

    Version next = current;
    next.pre.clear();
    if (!current.pre.empty()) {
        // 2.0.0-rc.3 -> 2.0.0: the number was chosen when the rc was made.
    } else if (!breaking.empty() && current.major > 0) {
        next = {current.major + 1, 0, 0, {}};
    } else if (!breaking.empty() || !features.empty()) {
        next = {current.major, current.minor + 1, 0, {}};
    } else {
        ++next.patch;
    }

    std::string text = "## " + next.text() + "\n";
    auto section = [&](const std::string& title, const std::vector<std::string>& entries) {
        if (entries.empty()) return;
        text += "\n### " + title + "\n";
        for (auto& e : entries) text += "- " + e + "\n";
    };
    section("Breaking changes", breaking);
    section("Features", features);
    section("Fixes", fixes);
    return Release{next, text};
}

// For C++ libraries "breaking" has a second meaning: the ABI. A new private member
// changes no source code of your users, but they have to compile again.
