# inventory_build: Checkpoint: a project from top to bottom
#
# The code is ready, the build isn't. This is the usual layout of a C++
# project, and you will meet it in many companies:
#
#     CMakeLists.txt
#     include/inventory/   public headers      --> library  inventory
#     src/                 the library                         ^   ^
#     app/                 the program         --> inventory_cli   |
#     tests/               unit tests          --> inventory_test -+
#     embedded/            another project that uses ours with add_subdirectory
#
# YOUR TASK: write the build, and repair one header.
# 1. A static library `inventory` (src/stock.cpp, src/report.cpp), also known as
#    inventory::inventory. It passes its include directory and C++23 on to its
#    users. src/ stays private.
# 2. The program `inventory_cli` (app/main.cpp). The file it creates is called
#    `inventory` (property OUTPUT_NAME). It gets the project's version as the
#    definition INVENTORY_VERSION, with quotes: "3.1.0".
# 3. An option INVENTORY_BUILD_TESTS. Its default is ON if we are the main
#    project, and OFF if we are a part of a bigger one. CMake knows: look up
#    PROJECT_IS_TOP_LEVEL.
# 4. With this option ON: a program `inventory_test` (tests/stock_test.cpp),
#    and two tests: `unit` runs it, `smoke` runs the real program and expects
#    the output "inventory 3.1.0". doctest is in
#    $ENV{CPPLING_ROOT}/third_party/doctest/include
# 5. When all this works, the linker has a complaint about
#    include/inventory/money.hpp. Repair that file.
#
# Check it:  ./cppling check inventory_build
# Stuck?     ./cppling hint inventory_build

cmake_minimum_required(VERSION 3.25)
project(inventory VERSION 3.1.0 LANGUAGES CXX)

# TODO

if(PROJECT_IS_TOP_LEVEL)
  include(checks.cmake)  # cppling's own checks; keep these lines at the end
endif()
