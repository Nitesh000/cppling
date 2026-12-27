# Nothing to do here. The task is in text/CMakeLists.txt.
cmake_minimum_required(VERSION 3.25)
project(cmake_usage LANGUAGES CXX)

add_subdirectory(text)
add_subdirectory(report)

add_executable(app app/main.cpp)
target_link_libraries(app PRIVATE report)

enable_testing()
add_test(NAME app_prints_the_report COMMAND app)
set_tests_properties(app_prints_the_report PROPERTIES PASS_REGULAR_EXPRESSION "tea\\.\\.\\.\\.4" TIMEOUT 20)
