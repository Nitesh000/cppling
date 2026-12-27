# cppling's checks. Nothing to change here.
if(NOT TARGET greeter)
  message(FATAL_ERROR "there is no target called 'greeter' yet")
endif()

get_target_property(type greeter TYPE)
if(NOT type STREQUAL "EXECUTABLE")
  message(SEND_ERROR "'greeter' should be a program, but it is a ${type}")
endif()

get_target_property(extensions greeter CXX_EXTENSIONS)
if(NOT DEFINED extensions OR extensions STREQUAL "extensions-NOTFOUND" OR extensions)
  message(SEND_ERROR "'greeter' may still use compiler extensions. Look at the property CXX_EXTENSIONS")
endif()

enable_testing()
add_test(NAME greeter_says_hello COMMAND greeter)
set_tests_properties(greeter_says_hello PROPERTIES PASS_REGULAR_EXPRESSION "^Hello, CMake!" TIMEOUT 20)
