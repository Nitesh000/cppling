# Not part of the task. It links `hardening` and looks at the result.
cmake_minimum_required(VERSION 3.25)
project(hardening_demo LANGUAGES CXX)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(Hardening.cmake)

add_executable(app main.cpp)
target_link_libraries(app PRIVATE hardening)

add_executable(other other.cpp)  # doesn't use hardening

# What do the settings mean for a release build and for a debug build? The project
# is configured a second time by the tests, as Debug.
file(GENERATE OUTPUT "${CMAKE_BINARY_DIR}/flags.txt" CONTENT
"compile $<JOIN:$<TARGET_PROPERTY:app,COMPILE_OPTIONS>, >
define $<JOIN:$<TARGET_PROPERTY:app,COMPILE_DEFINITIONS>, >
link $<JOIN:$<TARGET_PROPERTY:app,LINK_OPTIONS>, >
")

enable_testing()
add_test(NAME the_program_is_hardened COMMAND app)
add_test(NAME other_targets_are_not_affected COMMAND other)
add_test(NAME the_settings_are_complete
         COMMAND ${CMAKE_COMMAND} -DDIR=${CMAKE_BINARY_DIR} -DSYSTEM=${CMAKE_SYSTEM_NAME} -DTYPE=${CMAKE_BUILD_TYPE}
                 -P ${CMAKE_SOURCE_DIR}/check_flags.cmake)
if(CMAKE_BUILD_TYPE STREQUAL "Release")
    add_test(NAME configure_as_debug COMMAND ${CMAKE_COMMAND} -S ${CMAKE_SOURCE_DIR} -B ${CMAKE_BINARY_DIR}/debug
             -DCMAKE_BUILD_TYPE=Debug -DCMAKE_CXX_COMPILER=${CMAKE_CXX_COMPILER})
    add_test(NAME a_debug_build_has_no_fortify
             COMMAND ${CMAKE_COMMAND} -DDIR=${CMAKE_BINARY_DIR}/debug -DSYSTEM=${CMAKE_SYSTEM_NAME} -DTYPE=Debug
                     -P ${CMAKE_SOURCE_DIR}/check_flags.cmake)
    set_tests_properties(a_debug_build_has_no_fortify PROPERTIES DEPENDS configure_as_debug)
endif()
