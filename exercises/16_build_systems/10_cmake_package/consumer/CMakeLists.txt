# Somebody else's project. It knows nothing about our source folder.
cmake_minimum_required(VERSION 3.25)
project(consumer LANGUAGES CXX)

set(WANTED 1.2 CACHE STRING "Which version of units?")
find_package(units ${WANTED} REQUIRED)

add_executable(consumer main.cpp)
target_link_libraries(consumer PRIVATE units::units)
