# cmake_tests: solution

cmake_minimum_required(VERSION 3.25)
project(roman LANGUAGES CXX)

add_library(roman STATIC roman.cpp)
target_compile_features(roman PUBLIC cxx_std_23)
target_include_directories(roman PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

add_executable(roman_cli main.cpp)
target_link_libraries(roman_cli PRIVATE roman)

# Many projects get their test library with FetchContent, vcpkg or Conan. The
# result is the same: a target that you link to.
add_library(doctest INTERFACE)
target_include_directories(doctest SYSTEM INTERFACE $ENV{CPPLING_ROOT}/third_party/doctest/include)

# The logic is in a library, main.cpp is tiny. That is what makes it testable:
# two programs share the code, and nobody compiles it twice.
add_executable(roman_test roman_test.cpp)
target_link_libraries(roman_test PRIVATE roman doctest)

enable_testing()

# COMMAND with the name of a target runs that target, wherever it was built.
add_test(NAME unit COMMAND roman_test)

# One test through the front door. With PASS_REGULAR_EXPRESSION, ctest ignores
# the exit code and only looks at the output. ^ and $ matter: without them,
# "XXIV" would be fine too. (Backslash-r is for Windows line endings.)
add_test(NAME cli_prints COMMAND roman_cli 14)
set_tests_properties(cli_prints PROPERTIES PASS_REGULAR_EXPRESSION "^XIV\r?\n$")

# Error paths deserve tests as well. Careful: WILL_FAIL is satisfied by any
# failure, so one test like this shouldn't be the only one for an error.
add_test(NAME cli_rejects COMMAND roman_cli banana)
set_tests_properties(cli_rejects PROPERTIES WILL_FAIL TRUE)

# The default limit is 25 minutes. One endless loop would block your CI.
set_tests_properties(unit cli_prints cli_rejects PROPERTIES TIMEOUT 10)

include(checks.cmake)
