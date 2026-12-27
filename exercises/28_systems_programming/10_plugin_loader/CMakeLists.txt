cmake_minimum_required(VERSION 3.20)
project(plugin_loader LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# A MODULE is a shared library that nobody links to. It is only loaded while the
# program runs, with dlopen.
foreach(name shout counter old_version no_entry)
  add_library(${name} MODULE plugins/${name}.cpp)
  target_include_directories(${name} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
  set_target_properties(${name} PROPERTIES PREFIX "" SUFFIX ".plugin")
endforeach()

add_executable(plugin_loader_test
  plugin_loader.cpp
  plugin_loader_test.cpp
  $ENV{CPPLING_ROOT}/support/doctest_main.cpp)
target_include_directories(plugin_loader_test SYSTEM PRIVATE $ENV{CPPLING_ROOT}/third_party/doctest/include)
target_compile_options(plugin_loader_test PRIVATE -Wall -Wextra)
# dlopen lives in its own library on some systems. CMake knows its name.
target_link_libraries(plugin_loader_test PRIVATE ${CMAKE_DL_LIBS})
target_compile_definitions(plugin_loader_test PRIVATE PLUGIN_DIR="$<TARGET_FILE_DIR:shout>")
add_dependencies(plugin_loader_test shout counter old_version no_entry)

enable_testing()
add_test(NAME plugin_loader COMMAND plugin_loader_test)
