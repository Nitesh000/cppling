# cmake_options: solution

cmake_minimum_required(VERSION 3.25)
project(shop VERSION 2.4 LANGUAGES CXX)

# Prefix your options with the name of the project. In a big build, ten
# libraries share one cache, and everybody has an option called "TESTS".
option(SHOP_LOYALTY "Customers collect loyalty points" OFF)
set(SHOP_CURRENCY "EUR" CACHE STRING "Currency of all prices")

add_executable(shop main.cpp)
target_compile_features(shop PRIVATE cxx_std_23)

if(SHOP_LOYALTY)
  target_compile_definitions(shop PRIVATE SHOP_LOYALTY=1)
endif()
# The same in one line, with a generator expression:
#   target_compile_definitions(shop PRIVATE $<$<BOOL:${SHOP_LOYALTY}>:SHOP_LOYALTY=1>)

# The result goes into the build folder. So dev and release builds can exist
# side by side, each with its own config.hpp, and git stays clean.
configure_file(config.hpp.in ${CMAKE_CURRENT_BINARY_DIR}/config.hpp @ONLY)
target_include_directories(shop PRIVATE ${CMAKE_CURRENT_BINARY_DIR})

# Warnings are OUR decision about OUR code. PRIVATE keeps them away from people
# who use our libraries. MSVC has other names for them, so a portable project
# asks for the compiler.
add_library(shop_warnings INTERFACE)
target_compile_options(shop_warnings INTERFACE
  $<$<CXX_COMPILER_ID:GNU,Clang,AppleClang>:-Wall;-Wextra>
  $<$<CXX_COMPILER_ID:MSVC>:/W4>)
target_link_libraries(shop PRIVATE shop_warnings)

# -Werror belongs in the CI preset, not here. Otherwise the next compiler
# version, with one more warning, breaks the build of all your users.

include(checks.cmake)
