# cppling's checks. Nothing to change here.
if(NOT DEFINED CACHE{SHOP_LOYALTY})
  message(SEND_ERROR "step 1: there is no option SHOP_LOYALTY yet")
endif()
if(NOT DEFINED CACHE{SHOP_CURRENCY})
  message(SEND_ERROR "step 2: there is no cache setting SHOP_CURRENCY yet")
endif()
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/config.hpp")
  message(SEND_ERROR "step 2: config.hpp was written next to the sources. It belongs in the build folder")
elseif(NOT EXISTS "${CMAKE_CURRENT_BINARY_DIR}/config.hpp")
  message(SEND_ERROR "step 2: configure_file didn't create config.hpp in the build folder")
endif()

if(NOT TARGET shop_warnings)
  message(SEND_ERROR "step 3: there is no target called 'shop_warnings' yet")
else()
  get_target_property(options shop_warnings INTERFACE_COMPILE_OPTIONS)
  if(NOT options MATCHES "-Wall" OR NOT options MATCHES "-Wextra")
    message(SEND_ERROR "step 3: 'shop_warnings' doesn't pass on -Wall and -Wextra")
  endif()
  get_target_property(libs shop LINK_LIBRARIES)
  if(NOT libs MATCHES "shop_warnings")
    message(SEND_ERROR "step 3: 'shop' doesn't link to 'shop_warnings'")
  endif()
endif()

# The checks below build the project again with other settings. The inner
# builds must not start inner builds themselves.
if(NOT CPPLING_INNER_BUILD)
  enable_testing()
  add_test(NAME default_settings COMMAND shop)
  set_tests_properties(default_settings PROPERTIES
    PASS_REGULAR_EXPRESSION "shop 2\\.4, prices in EUR, loyalty points: off")

  function(check_build name expected)
    add_test(NAME ${name} COMMAND ${CMAKE_COMMAND}
      "-DSOURCE=${CMAKE_CURRENT_SOURCE_DIR}" "-DBUILD=${CMAKE_CURRENT_BINARY_DIR}/inner-${name}"
      "-DARGS=${ARGN}" "-DEXPECTED=${expected}" -P "${CMAKE_CURRENT_SOURCE_DIR}/check_build.cmake")
    set_tests_properties(${name} PROPERTIES TIMEOUT 120)
  endfunction()
  check_build(settings_from_the_command_line "prices in CHF, loyalty points: on" "-DSHOP_LOYALTY=ON -DSHOP_CURRENCY=CHF")
  check_build(preset_dev "prices in EUR, loyalty points: on, asserts: on" "--preset dev")
  check_build(preset_release "prices in USD, loyalty points: off, asserts: off" "--preset release")
endif()
