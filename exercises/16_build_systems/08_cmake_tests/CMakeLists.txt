# cmake_tests: Let ctest do the testing
#
# ctest runs a list of commands. Exit code 0 means passed. Such a command can
# be a unit test program, or the real program with some arguments:
#
#     enable_testing()                          # once, in the top-level file
#     add_test(NAME version COMMAND game --version)
#     set_tests_properties(version PROPERTIES
#       PASS_REGULAR_EXPRESSION "^2\\.")        # look at the output instead
#
# A header-only library like doctest becomes an INTERFACE library: a target
# that compiles nothing, and only passes settings on to its users.
#
#     add_library(maths INTERFACE)
#     target_include_directories(maths SYSTEM INTERFACE path/to/include)
#
# SYSTEM means: these are not our files, please no warnings about them.
#
# YOUR TASK: the targets `roman` and `roman_cli` exist. Add:
# 1. An INTERFACE library `doctest`. The include directory is
#    $ENV{CPPLING_ROOT}/third_party/doctest/include
# 2. A program `roman_test` from roman_test.cpp, and a test `unit` that runs it.
# 3. A test `cli_prints`: `roman_cli 14` prints exactly XIV and a line break.
# 4. A test `cli_rejects`: `roman_cli banana` must fail, so the property
#    WILL_FAIL turns the result around.
# 5. Every test gets a TIMEOUT of at most 30 seconds.
#
# Check it:  ./cppling check cmake_tests
# Stuck?     ./cppling hint cmake_tests

cmake_minimum_required(VERSION 3.25)
project(roman LANGUAGES CXX)

add_library(roman STATIC roman.cpp)
target_compile_features(roman PUBLIC cxx_std_23)
target_include_directories(roman PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

add_executable(roman_cli main.cpp)
target_link_libraries(roman_cli PRIVATE roman)

# TODO

include(checks.cmake)  # cppling's own checks; keep this line at the end
