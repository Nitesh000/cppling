# cmake_package: solution

cmake_minimum_required(VERSION 3.25)
project(units VERSION 1.4.0 LANGUAGES CXX)

add_library(units STATIC src/length.cpp)

# Why an alias? People may use the library installed (find_package) or as part
# of their sources (add_subdirectory, FetchContent). Now both write
# units::units. And a typo in a name with :: is an error at once, while a plain
# name would silently become the linker flag -lunist.
add_library(units::units ALIAS units)

target_compile_features(units PUBLIC cxx_std_23)

# Without the generator expressions, the path of YOUR home folder would end up
# in the installed file. CMake refuses that. The second path is relative to
# wherever the package lies, so it can be moved.
target_include_directories(units PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include>)

include(GNUInstallDirs)
install(TARGETS units EXPORT unitsTargets)
install(DIRECTORY include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})

# A library with dependencies of its own would write unitsConfig.cmake by hand:
# first find_dependency(...) for each of them, then include(unitsTargets.cmake).
# We have none, so the export can be the config file itself.
set(package_dir ${CMAKE_INSTALL_LIBDIR}/cmake/units)
install(EXPORT unitsTargets NAMESPACE units:: FILE unitsConfig.cmake DESTINATION ${package_dir})

# SameMajorVersion is the promise of semantic versioning: 1.4 can replace 1.2,
# but not 2.0. Before 1.0, SameMinorVersion is more honest.
include(CMakePackageConfigHelpers)
write_basic_package_version_file(${CMAKE_CURRENT_BINARY_DIR}/unitsConfigVersion.cmake
  VERSION ${PROJECT_VERSION}
  COMPATIBILITY SameMajorVersion)
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/unitsConfigVersion.cmake DESTINATION ${package_dir})

include(checks.cmake)
