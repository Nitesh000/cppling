// error_codes: solution

#pragma once

#include <cstdint>
#include <filesystem>
#include <string>
#include <system_error>

enum class RobotError { ok = 0, battery_empty, path_blocked, no_permission };

template <>
struct std::is_error_code_enum<RobotError> : std::true_type {};

class RobotCategory : public std::error_category {
public:
    const char* name() const noexcept override { return "robot"; }

    std::string message(int number) const override {
        // No `default:`, so the compiler warns when somebody adds an error and
        // forgets its message. Unknown numbers arrive behind the switch.
        switch (static_cast<RobotError>(number)) {
            case RobotError::ok: return "ok";
            case RobotError::battery_empty: return "battery empty";
            case RobotError::path_blocked: return "path blocked";
            case RobotError::no_permission: return "no permission";
        }
        return "unknown robot error";
    }

    std::error_condition default_error_condition(int number) const noexcept override {
        // An error_code says exactly what happened, an error_condition is a
        // question many codes can answer with yes: "is this about permission?"
        switch (static_cast<RobotError>(number)) {
            case RobotError::path_blocked: return std::errc::device_or_resource_busy;
            case RobotError::no_permission: return std::errc::permission_denied;
            default: return std::error_condition(number, *this);
        }
    }
};

inline const std::error_category& robot_category() {
    static const RobotCategory category;
    return category;
}

// Found through argument-dependent lookup, so it must be in the namespace of
// the enum.
inline std::error_code make_error_code(RobotError e) { return {static_cast<int>(e), robot_category()}; }

inline std::uintmax_t file_size_or(const std::filesystem::path& path, std::uintmax_t replacement) {
    // Asking `exists(path)` first and then calling the throwing version would be
    // a race: the file can disappear in between. Try it, then look at the error.
    std::error_code ec;
    std::uintmax_t size = std::filesystem::file_size(path, ec);
    return ec ? replacement : size;
}
