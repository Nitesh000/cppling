# Nothing to do here: a C program that uses a C++ library.
cmake_minimum_required(VERSION 3.25)
project(c_api LANGUAGES C CXX)

add_library(wordcount STATIC wordcount.cpp)
target_compile_features(wordcount PUBLIC cxx_std_23)
target_include_directories(wordcount PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

add_executable(client client.c)
target_link_libraries(client PRIVATE wordcount)
set_target_properties(client PROPERTIES C_STANDARD 11 LINKER_LANGUAGE CXX)

enable_testing()
add_test(NAME c_client COMMAND client)
set_tests_properties(c_client PROPERTIES TIMEOUT 20)
