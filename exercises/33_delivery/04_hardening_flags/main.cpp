// Not part of the task. Asks the compiler which settings it was given.
#include <iostream>
#include <string_view>
#include <vector>  // a header of the library, so that its macros are known

int main() {
    int problems = 0;
    auto check = [&](bool ok, std::string_view text) {
        if (!ok) std::cout << "  - " << text << '\n';
        problems += !ok;
    };

    const std::string_view file = __FILE__;
    check(!file.starts_with('/'), "__FILE__ shows where it was built: " __FILE__);

#if defined(__SSP_STRONG__) || defined(__SSP_ALL__)
    check(true, "");
#else
    check(false, "the stack protector is off");
#endif

#if defined(_GLIBCXX_ASSERTIONS) || defined(_LIBCPP_HARDENING_MODE)
    check(true, "");
#else
    check(false, "v[7] of a vector with 3 elements isn't noticed");
#endif

    if (problems) std::cout << problems << " seat belts are missing\n";
    return problems ? 1 : 0;
}
