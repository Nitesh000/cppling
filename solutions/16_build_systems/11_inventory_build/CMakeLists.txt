# inventory_build: solution

cmake_minimum_required(VERSION 3.25)
project(inventory VERSION 3.1.0 LANGUAGES CXX)

# --- the library: nearly all the code -----------------------------------------
add_library(inventory STATIC src/stock.cpp src/report.cpp)
add_library(inventory::inventory ALIAS inventory)
target_compile_features(inventory PUBLIC cxx_std_23)

# CMAKE_CURRENT_SOURCE_DIR, not CMAKE_SOURCE_DIR: the latter is the folder of
# the main project, and that is somebody else's when we are embedded.
# src/ needs no entry: "layout.hpp" is found next to report.cpp.
target_include_directories(inventory PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

# --- the program: a thin shell around the library -----------------------------
add_executable(inventory_cli app/main.cpp)
target_link_libraries(inventory_cli PRIVATE inventory::inventory)
# The version has ONE home: the project() line. The definition contains quotes,
# so C++ sees a string. CMake escapes them for the shell.
target_compile_definitions(inventory_cli PRIVATE INVENTORY_VERSION="${PROJECT_VERSION}")
# Two targets can't both be called "inventory", but two files can.
set_target_properties(inventory_cli PROPERTIES OUTPUT_NAME inventory)

# --- the tests: only for people who work on this project ----------------------
# Users of the library shouldn't wait for our tests, or need our test library.
option(INVENTORY_BUILD_TESTS "Build the tests of inventory" ${PROJECT_IS_TOP_LEVEL})
if(INVENTORY_BUILD_TESTS)
  enable_testing()
  add_executable(inventory_test tests/stock_test.cpp)
  target_link_libraries(inventory_test PRIVATE inventory::inventory)
  target_include_directories(inventory_test SYSTEM PRIVATE $ENV{CPPLING_ROOT}/third_party/doctest/include)

  add_test(NAME unit COMMAND inventory_test)
  add_test(NAME smoke COMMAND inventory_cli)
  set_tests_properties(smoke PROPERTIES PASS_REGULAR_EXPRESSION "inventory 3\\.1\\.0")
  set_tests_properties(unit smoke PROPERTIES TIMEOUT 20)
endif()

if(PROJECT_IS_TOP_LEVEL)
  include(checks.cmake)
endif()
