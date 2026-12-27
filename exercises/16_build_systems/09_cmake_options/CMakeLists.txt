# cmake_options: One source, many builds
#
# Users of your project can switch parts on and off. They write
# `cmake -S . -B build -DWITH_SOUND=OFF`, and you react:
#
#     option(WITH_SOUND "Play sounds" ON)
#     set(LANGUAGE "en" CACHE STRING "Language of the menus")
#     if(WITH_SOUND)
#       target_compile_definitions(game PRIVATE WITH_SOUND=1)
#     endif()
#
# configure_file(in out @ONLY) copies a file and replaces @LANGUAGE@ by its
# value. Generated files belong in the build folder, never next to the sources.
#
# Nobody wants to type ten -D flags. CMakePresets.json gives such a set a name:
# `cmake --preset ci`. A preset can inherit from another one.
#
# YOUR TASK, in this file:
# 1. An option SHOP_LOYALTY, normally OFF. If it is ON, the program is compiled
#    with the definition SHOP_LOYALTY=1.
# 2. A text setting SHOP_CURRENCY, normally "EUR". Turn config.hpp.in into
#    ${CMAKE_CURRENT_BINARY_DIR}/config.hpp, and let the program find it.
# 3. An INTERFACE library shop_warnings with the options -Wall and -Wextra. The
#    program links to it.
# In CMakePresets.json, two presets that inherit from "base":
# 4. "dev": CMAKE_BUILD_TYPE Debug, SHOP_LOYALTY ON
# 5. "release": CMAKE_BUILD_TYPE Release, SHOP_CURRENCY USD
#
# Check it:  ./cppling check cmake_options
# Stuck?     ./cppling hint cmake_options

cmake_minimum_required(VERSION 3.25)
project(shop VERSION 2.4 LANGUAGES CXX)

add_executable(shop main.cpp)
target_compile_features(shop PRIVATE cxx_std_23)

# TODO

include(checks.cmake)  # cppling's own checks; keep this line at the end
