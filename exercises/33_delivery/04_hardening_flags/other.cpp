// Not part of the task. This target doesn't link `hardening`, so it must not get
// any of the settings.
#include <iostream>

int main() {
#if defined(_GLIBCXX_ASSERTIONS)
    std::cout << "  - this target didn't ask for hardening, but it got it: don't use global settings\n";
    return 1;
#else
    return 0;
#endif
}
