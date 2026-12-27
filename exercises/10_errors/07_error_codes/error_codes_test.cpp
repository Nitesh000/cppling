#include "error_codes.hpp"

#include <doctest/doctest.h>

#include <unistd.h>

#include <filesystem>
#include <fstream>
#include <string>
#include <system_error>

namespace fs = std::filesystem;

namespace {
std::error_code drive(int battery, bool wall) {
    if (battery == 0) return RobotError::battery_empty;  // uses your make_error_code
    if (wall) return RobotError::path_blocked;
    return {};
}
}  // namespace

TEST_CASE("a RobotError becomes an error_code") {
    std::error_code ec = RobotError::battery_empty;
    CHECK_MESSAGE(static_cast<bool>(ec), "an error_code that holds an error must be true");
    CHECK(ec.value() == static_cast<int>(RobotError::battery_empty));
    CHECK_MESSAGE(&ec.category() == &robot_category(), "the code must belong to robot_category()");
}

TEST_CASE("ok is not an error") {
    std::error_code ec = RobotError::ok;
    CHECK_FALSE(static_cast<bool>(ec));
}

TEST_CASE("the category has a name and messages") {
    CHECK(std::string(robot_category().name()) == "robot");
    CHECK(robot_category().message(0) == "ok");
    CHECK(robot_category().message(1) == "battery empty");
    CHECK(robot_category().message(2) == "path blocked");
    CHECK(robot_category().message(3) == "no permission");
    CHECK(robot_category().message(99) == "unknown robot error");
    CHECK(std::error_code(RobotError::path_blocked).message() == "path blocked");
}

TEST_CASE("callers can compare with the exact error") {
    CHECK(drive(0, false) == RobotError::battery_empty);
    CHECK(drive(5, true) == RobotError::path_blocked);
    CHECK(drive(5, true) != RobotError::battery_empty);
    CHECK_FALSE(static_cast<bool>(drive(5, false)));
}

TEST_CASE("callers can compare with a general condition") {
    CHECK(drive(5, true) == std::errc::device_or_resource_busy);
    CHECK(make_error_code(RobotError::no_permission) == std::errc::permission_denied);
    CHECK_FALSE(drive(5, true) == std::errc::permission_denied);
    CHECK_MESSAGE(drive(0, false) != std::errc::operation_not_permitted,
                  "battery_empty has the number 1, but it has nothing to do with errno 1");
}

TEST_CASE("an error_code can travel inside an exception") {
    try {
        throw std::system_error(make_error_code(RobotError::battery_empty), "robot 7");
    } catch (const std::system_error& e) {
        CHECK(e.code() == RobotError::battery_empty);
        CAPTURE(e.what());
        CHECK(std::string(e.what()).find("battery empty") != std::string::npos);
    }
}

TEST_CASE("file_size_or returns the size of a file") {
    fs::path file = fs::temp_directory_path() / ("cppling_error_codes_" + std::to_string(getpid()));
    std::ofstream(file) << "12345";
    CHECK(file_size_or(file, 99) == 5);
    std::ofstream(file, std::ios::trunc).close();
    CHECK_MESSAGE(file_size_or(file, 99) == 0, "an empty file has a size: 0");
    fs::remove(file);
}

TEST_CASE("file_size_or returns the replacement when there is no file") {
    CHECK(file_size_or(fs::temp_directory_path() / "cppling_no_such_file", 99) == 99);
}
