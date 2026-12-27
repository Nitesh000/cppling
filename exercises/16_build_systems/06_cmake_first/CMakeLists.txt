# cmake_first: Your first CMakeLists.txt
#
# So far, cppling called the compiler for you. Real projects describe WHAT they
# consist of, and CMake finds out HOW to build it, on every system. A
# description is a list of targets (programs and libraries) and their properties:
#
#     add_executable(game main.cpp world.cpp)
#     target_compile_features(game PRIVATE cxx_std_20)      # at least C++20
#     set_target_properties(game PROPERTIES CXX_EXTENSIONS OFF)
#
# The last line asks for standard C++, without the compiler's own additions.
# This is how you use it by hand, in any project:
#
#     cmake -S . -B build        # configure: read this file, write build/
#     cmake --build build        # compile and link
#     ctest --test-dir build     # run the tests
#
# YOUR TASK: describe a program called `greeter`. It consists of main.cpp and
# greeting.cpp, needs C++23, and uses no compiler extensions.
#
# Check it:  ./cppling check cmake_first
# Stuck?     ./cppling hint cmake_first

cmake_minimum_required(VERSION 3.25)
project(greeter LANGUAGES CXX)

# TODO

include(checks.cmake)  # cppling's own checks; keep this line at the end
