// error_codes: The language of the operating system
//
// Operating systems report problems as numbers: 2 means "no such file" on
// Linux. `std::error_code` wraps such a number together with its category, which
// knows the family of the number and can turn it into text:
//
//     std::error_code ec;
//     std::filesystem::remove("notes.txt", ec);     // doesn't throw
//     if (ec) std::cerr << ec.message() << '\n';
//     if (ec == std::errc::permission_denied) ...   // compare portably
//
// `ec` is "false" when its number is 0. Most std::filesystem functions exist
// twice: one throws, one fills in an error_code. Networking libraries such as
// Asio do the same.
//
// You can give your own enum the same abilities. It needs three pieces:
//
//     your enum --make_error_code--> std::error_code { number, category }
//                                                         |
//              a class derived from std::error_category --+-- name(), message()
//
// The category can also translate its numbers to general conditions, so that
// callers can write `ec == std::errc::...` without knowing your enum.
//
// YOUR TASK: a robot reports problems as RobotError.
//   1. RobotCategory: name() is "robot". The messages are "ok", "battery empty",
//      "path blocked" and "no permission", else "unknown robot error".
//   2. default_error_condition: path_blocked means the same as
//      std::errc::device_or_resource_busy, no_permission the same as
//      std::errc::permission_denied. For all others, keep the line that is there.
//   3. make_error_code connects a RobotError with the category.
//   4. file_size_or returns the size of a file, and the replacement if the size
//      cannot be found out. It must not throw.
//
// Check it:  ./cppling check error_codes
// Stuck?     ./cppling hint error_codes

#pragma once

#include <cstdint>
#include <filesystem>
#include <string>
#include <system_error>

// 0 must mean success, because error_code treats 0 as "no error".
enum class RobotError { ok = 0, battery_empty, path_blocked, no_permission };

// Tells the standard library that a RobotError may be turned into an error_code.
template <>
struct std::is_error_code_enum<RobotError> : std::true_type {};

class RobotCategory : public std::error_category {
public:
    const char* name() const noexcept override {
        return "TODO";
    }

    std::string message(int number) const override {
        // Tip: static_cast<RobotError>(number) gives you the enum back.
        (void)number;  // TODO
        return "TODO";
    }

    std::error_condition default_error_condition(int number) const noexcept override {
        // TODO
        return std::error_condition(number, *this);
    }
};

// Categories are compared by address, so there must be only one object.
inline const std::error_category& robot_category() {
    static const RobotCategory category;
    return category;
}

inline std::error_code make_error_code(RobotError e) {
    (void)e;  // TODO
    return std::error_code();
}

inline std::uintmax_t file_size_or(const std::filesystem::path& path, std::uintmax_t replacement) {
    // TODO: this version throws for a missing file.
    (void)replacement;
    return std::filesystem::file_size(path);
}
