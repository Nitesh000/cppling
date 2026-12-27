# cmake_first: solution

# The version is a promise about behaviour: "written for CMake 3.25". Newer
# versions of CMake then act like 3.25 where they differ.
cmake_minimum_required(VERSION 3.25)
project(greeter LANGUAGES CXX)

# The headers needn't be listed: CMake asks the compiler which files include
# them. Tempting, but better avoided: file(GLOB ... *.cpp). CMake doesn't
# notice new files then until somebody configures again.
add_executable(greeter main.cpp greeting.cpp)

# Older projects write set(CMAKE_CXX_STANDARD 23) and change global settings.
# The target_* commands describe one target, so they are easier to reason
# about, and libraries can pass their needs on to their users.
target_compile_features(greeter PRIVATE cxx_std_23)

# With extensions, GCC gets -std=gnu++23 instead of -std=c++23, and code that
# works for you may not compile elsewhere.
set_target_properties(greeter PROPERTIES CXX_EXTENSIONS OFF)

include(checks.cmake)
