# hardening_flags: solution

add_library(hardening INTERFACE)

target_compile_options(hardening INTERFACE
    -fstack-protector-strong
    -Wformat -Wformat-security
    # -U and -D stay in one string with SHELL:, because CMake removes options that
    # appear twice, and the order of the two matters. "Not Debug" also covers
    # RelWithDebInfo, which many teams deliver.
    "$<$<NOT:$<CONFIG:Debug>>:SHELL:-U_FORTIFY_SOURCE -D_FORTIFY_SOURCE=3>"
    # Also changes the paths in the debug information. The debugger then needs
    # `set substitute-path . /path/to/source`.
    "-ffile-prefix-map=${CMAKE_SOURCE_DIR}=."
)

# Each library only knows its own macro and ignores the other one. So no check for
# the compiler is needed.
target_compile_definitions(hardening INTERFACE
    _GLIBCXX_ASSERTIONS
    _LIBCPP_HARDENING_MODE=_LIBCPP_HARDENING_MODE_FAST
)

# The linker of macOS doesn't know these options.
target_link_options(hardening INTERFACE
    $<$<PLATFORM_ID:Linux>:-Wl,-z,relro>
    $<$<PLATFORM_ID:Linux>:-Wl,-z,now>
)

# Also worth it: position independent executables (CMAKE_POSITION_INDEPENDENT_CODE
# together with include(CheckPIESupported)), -fcf-protection=full on x86, and
# -fstack-clash-protection. The OpenSSF keeps a good, current list. Other enemies of
# reproducible builds are __DATE__ and __TIME__: set SOURCE_DATE_EPOCH.
