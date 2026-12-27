# Another project, which contains ours as one of its parts.
cmake_minimum_required(VERSION 3.25)
project(warehouse LANGUAGES CXX)

add_subdirectory(${INVENTORY_SOURCE} inventory)

add_executable(warehouse main.cpp)
target_link_libraries(warehouse PRIVATE inventory::inventory)

if(TARGET inventory_test)
  message(FATAL_ERROR "a bigger project contains inventory, and has to build inventory's tests as well. Look at step 3")
endif()
