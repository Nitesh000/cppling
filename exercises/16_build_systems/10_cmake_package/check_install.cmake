# Installs the library, moves it somewhere else, and uses it from consumer/.
function(run title)
  execute_process(COMMAND ${ARGN} RESULT_VARIABLE failed OUTPUT_VARIABLE out ERROR_VARIABLE out)
  if(failed)
    message(FATAL_ERROR "${title}\n${out}")
  endif()
endfunction()

set(work "${BUILD}/install-check")
file(REMOVE_RECURSE "${work}")
run("cmake --install fails:" ${CMAKE_COMMAND} --install "${BUILD}" --prefix "${work}/first")

file(GLOB_RECURSE files RELATIVE "${work}/first" "${work}/first/*")
list(JOIN files "\n    " shown)
message("installed files:\n    ${shown}\n")

foreach(name length.hpp unitsConfig.cmake unitsConfigVersion.cmake)
  if(NOT files MATCHES "${name}")
    message(FATAL_ERROR "${name} was not installed")
  endif()
endforeach()
if(NOT files MATCHES "include/units/length\\.hpp")
  message(FATAL_ERROR "length.hpp is in the wrong folder. Users write #include \"units/length.hpp\"")
endif()

# An installed package has to work wherever it is unpacked.
file(RENAME "${work}/first" "${work}/moved")

run("consumer/ can't be configured with the installed library:"
  ${CMAKE_COMMAND} -S "${SOURCE}/consumer" -B "${work}/consumer" "-DCMAKE_PREFIX_PATH=${work}/moved")
run("consumer/ finds the library, but doesn't build:" ${CMAKE_COMMAND} --build "${work}/consumer")

file(STRINGS "${work}/consumer/CMakeCache.txt" found REGEX "^units_DIR")
if(NOT found MATCHES "install-check/moved")
  message(FATAL_ERROR "consumer/ used another copy of units: ${found}")
endif()
execute_process(COMMAND "${work}/consumer/consumer${EXE}" OUTPUT_VARIABLE out)
if(NOT out MATCHES "304\\.8 metres")
  message(FATAL_ERROR "the consumer should print 304.8 metres, but it prints: ${out}")
endif()

# We are version 1.4. Who asks for 2.0 or 1.9 must not get us.
foreach(wanted 2.0 1.9)
  execute_process(COMMAND ${CMAKE_COMMAND} -S "${SOURCE}/consumer" -B "${work}/consumer-${wanted}"
    "-DCMAKE_PREFIX_PATH=${work}/moved" -DWANTED=${wanted}
    RESULT_VARIABLE refused OUTPUT_QUIET ERROR_QUIET)
  if(NOT refused)
    message(FATAL_ERROR "somebody asked for units ${wanted} and got our version 1.4. Look at the version file")
  endif()
endforeach()
foreach(wanted 1.0 1.4)
  execute_process(COMMAND ${CMAKE_COMMAND} -S "${SOURCE}/consumer" -B "${work}/consumer-${wanted}"
    "-DCMAKE_PREFIX_PATH=${work}/moved" -DWANTED=${wanted}
    RESULT_VARIABLE refused OUTPUT_QUIET ERROR_QUIET)
  if(refused)
    message(FATAL_ERROR "somebody asked for units ${wanted}. Our 1.4 is compatible, but it was refused")
  endif()
endforeach()
