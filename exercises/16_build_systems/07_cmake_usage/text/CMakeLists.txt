# cmake_usage: Bug hunt: who may see what
#
# Libraries have needs of their own, and they pass needs on to their users.
# One word on each target_* command says which it is:
#
#     PRIVATE     only for building this target
#     INTERFACE   only for targets that link to this one
#     PUBLIC      both
#
#     target_include_directories(engine PUBLIC include PRIVATE src)
#     target_link_libraries(engine PUBLIC maths PRIVATE zip)
#
# The rule: does the thing appear in my PUBLIC HEADERS? Then it is PUBLIC.
# Here the program `app` only links to `report`. Everything else must arrive
# through the chain:   app --> report --> text
#
# YOUR TASK: repair text/CMakeLists.txt and report/CMakeLists.txt.
# - app and report can use text's public headers, in text/include.
# - Nobody outside can see text/src, or the definition TEXT_INTERNAL_TRACE.
# Change only these two files. In report, one word is enough.
#
# Check it:  ./cppling check cmake_usage
# Stuck?     ./cppling hint cmake_usage

add_library(text STATIC src/pad.cpp)
target_compile_features(text PUBLIC cxx_std_23)
target_include_directories(text PRIVATE include src)
target_compile_definitions(text PUBLIC TEXT_INTERNAL_TRACE=1)
