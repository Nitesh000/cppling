# hardening_flags: Seat belts from the compiler
#
# Even good teams make mistakes with memory. Compilers can add seat belts to the
# finished program: they turn many attacks into a simple crash, and cost only a
# few percent of speed. Linux distributions build everything this way:
#
#   -fstack-protector-strong   a secret value guards the return address
#   -D_FORTIFY_SOURCE=3        memcpy & co. check the size of the target, where the
#                              compiler knows it. Works only with optimisation
#   -D_GLIBCXX_ASSERTIONS      v[7] of a vector with 3 elements stops the program
#                              (GCC's library). For Clang's library it is
#                              -D_LIBCPP_HARDENING_MODE=_LIBCPP_HARDENING_MODE_FAST
#   -Wformat -Wformat-security printf(text_of_the_user) becomes a warning
#
# The second subject is REPRODUCIBLE BUILDS: the same source gives the same bytes,
# on every computer. Then anybody can check that a program really comes from its
# source. One enemy is __FILE__, which contains the folder of the person who built
# it: /home/ada/secret-project/main.cpp. The compiler can replace a prefix:
#
#     -ffile-prefix-map=<old>=<new>
#
# In CMake such settings live in an INTERFACE library. It has no source files, only
# demands on everybody who links it:
#
#     add_library(warnings INTERFACE)
#     target_compile_options(warnings INTERFACE -Wall)
#     target_link_libraries(app PRIVATE warnings)      # now app has -Wall
#
# YOUR TASK: fill the INTERFACE library `hardening`. CMakeLists.txt links it.
#   1. the four groups of flags above. Some systems define _FORTIFY_SOURCE already,
#      so put -U_FORTIFY_SOURCE directly before the new definition
#   2. _FORTIFY_SOURCE only if the build isn't Debug: without optimisation it only
#      gives warnings. Use a generator expression: $<$<NOT:$<CONFIG:Debug>>:...>
#   3. __FILE__ doesn't contain the source folder any more: "./main.cpp", or
#      "main.cpp"
#   4. on Linux, the linker options -Wl,-z,relro and -Wl,-z,now: the table with the
#      addresses of library functions becomes read-only
#   5. nothing global: no add_compile_options, no CMAKE_CXX_FLAGS. Other targets
#      must not be affected
#
# Check it:  ./cppling check hardening_flags
# Stuck?     ./cppling hint hardening_flags

add_library(hardening INTERFACE)
