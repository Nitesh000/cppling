// semver_changelog: What does 2.0.0 promise?
//
// A version number is a promise to everybody who uses your library. SEMANTIC
// VERSIONING gives each part a meaning: MAJOR.MINOR.PATCH
//
//     1.4.2 -> 1.4.3   a bug is fixed, update without fear
//     1.4.2 -> 1.5.0   something new, the old things still work
//     1.4.2 -> 2.0.0   something you use may be gone: read before you update
//
// A version can have a pre-release: 2.0.0-rc.1 comes BEFORE 2.0.0.
//
// If the commit messages follow a simple form ("Conventional Commits"), a program
// can choose the next number, and write the changelog too:
//
//     fix: don't crash on empty files
//     feat(parser): read hexadecimal numbers
//     feat!: remove the function open_file          the "!" means: breaking change
//
// YOUR TASK: three functions.
//   parse(text)     strict: three numbers without leading zeros, perhaps "-" and a
//                   pre-release: parts separated by dots, each one made of letters,
//                   digits and "-", not empty. A part of digits only has no leading
//                   zero. Everything else is std::nullopt
//   operator<=>     major, minor, patch as numbers. Without a pre-release is greater
//                   than with one. Pre-releases are compared part by part: numbers
//                   as numbers, texts by their bytes, a number is less than a text,
//                   and if all are the same, more parts are greater
//   release(v, commits)   the next version and its changelog
//                   breaking -> major, feat -> minor, fix or perf -> patch. The
//                   strongest one wins. Nothing of it: std::nullopt, no release.
//                   As long as major is 0, breaking changes only raise minor. The
//                   next version of a pre-release is the same version without it
//     The text has the sections in this order; empty ones are left out:
//         ## 1.5.0
//
//         ### Breaking changes
//         - remove the function open_file
//
//         ### Features
//         - parser: read hexadecimal numbers
//
//         ### Fixes
//         - don't crash on empty files
//     perf belongs to the fixes. A breaking commit is only in the first section.
//     Other types (docs, chore, ...) appear only if they are breaking. Commits
//     without this form are ignored. There is a line break after each line, and no
//     empty line at the end
//
// Check it:  ./cppling check semver_changelog
// Stuck?     ./cppling hint semver_changelog

#pragma once

#include <compare>
#include <cstddef>
#include <optional>
#include <regex>
#include <string>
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
    // TODO
    return std::nullopt;
}

inline std::strong_ordering operator<=>(const Version& a, const Version& b) {
    // TODO
    return a.major <=> b.major;
}
inline bool operator==(const Version& a, const Version& b) { return (a <=> b) == 0; }

struct Release {
    Version version;
    std::string changelog;
};

inline std::optional<Release> release(const Version& current, const std::vector<std::string>& commits) {
    // TODO
    return std::nullopt;
}
