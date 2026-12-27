# cppling's checks. Nothing to change here.
if(NOT TARGET units::units)
  message(SEND_ERROR "inside this project there is no target units::units yet")
endif()

enable_testing()
add_test(NAME somebody_else_can_use_it COMMAND ${CMAKE_COMMAND}
  "-DSOURCE=${CMAKE_CURRENT_SOURCE_DIR}" "-DBUILD=${CMAKE_CURRENT_BINARY_DIR}"
  "-DEXE=${CMAKE_EXECUTABLE_SUFFIX}" -P "${CMAKE_CURRENT_SOURCE_DIR}/check_install.cmake")
set_tests_properties(somebody_else_can_use_it PROPERTIES TIMEOUT 120)
