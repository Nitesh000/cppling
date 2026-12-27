# Part of cmake_usage. The task is described in text/CMakeLists.txt.

add_library(report STATIC src/report.cpp)
target_include_directories(report PUBLIC include)
target_link_libraries(report PRIVATE text)
