# cmake_package: A library for other people
#
# `find_package(fmt 11 REQUIRED)` finds an installed library, and then
# `target_link_libraries(app PRIVATE fmt::fmt)` is all a user has to write.
# Somebody had to prepare that. Now it's your turn. `cmake --install` creates:
#
#     prefix/include/units/length.hpp
#     prefix/lib/libunits.a
#     prefix/lib/cmake/units/unitsConfig.cmake         <- describes the target
#     prefix/lib/cmake/units/unitsConfigVersion.cmake  <- answers "is 1.2 ok?"
#
# The pieces, for a library called `zip`:
#
#     include(GNUInstallDirs)                     # standard names for folders
#     install(TARGETS zip EXPORT zipTargets)      # the file libzip.a
#     install(DIRECTORY include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
#     install(EXPORT zipTargets NAMESPACE zip:: FILE zipConfig.cmake
#             DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/zip)
#
# Include paths differ: here `include` in the sources, later `prefix/include`.
# $<BUILD_INTERFACE:...> and $<INSTALL_INTERFACE:...> say which is for when.
#
# YOUR TASK: make `units` installable, so that the project in consumer/ finds
# it and links to units::units. The version file comes from
# write_basic_package_version_file (include CMakePackageConfigHelpers), and
# promises compatibility within the same major version. Inside this project,
# units::units should work too: add an ALIAS.
#
# Check it:  ./cppling check cmake_package
# Stuck?     ./cppling hint cmake_package

cmake_minimum_required(VERSION 3.25)
project(units VERSION 1.4.0 LANGUAGES CXX)

add_library(units STATIC src/length.cpp)
target_compile_features(units PUBLIC cxx_std_23)
target_include_directories(units PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

# TODO

include(checks.cmake)  # cppling's own checks; keep this line at the end
