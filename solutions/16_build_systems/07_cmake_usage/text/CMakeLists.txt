# cmake_usage: solution

add_library(text STATIC src/pad.cpp)

# Our headers use modern C++, so our users need it too: PUBLIC.
target_compile_features(text PUBLIC cxx_std_23)

# Users include "text/pad.hpp", so they need `include`. `src` stays ours.
# Putting it on the public path would work today, and one day somebody would
# depend on fill.hpp, and we could never change it again.
target_include_directories(text
  PUBLIC include
  PRIVATE src)

# No public header mentions the definition. If it leaked, changing it would
# recompile every user, and might change their code.
target_compile_definitions(text PRIVATE TEXT_INTERNAL_TRACE=1)
