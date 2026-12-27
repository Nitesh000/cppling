# cmake_usage: solution, part 2

add_library(report STATIC src/report.cpp)
target_include_directories(report PUBLIC include)

# report.hpp includes "text/pad.hpp", so whoever uses report needs text's
# headers as well. If only report.cpp used text, PRIVATE would be right.
#
# The shortcut include_directories(...) in the top-level file also makes this
# compile. It hides the real dependencies, until you move the library.
target_link_libraries(report PUBLIC text)
