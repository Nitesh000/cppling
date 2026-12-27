#include <iostream>

#include "report/report.hpp"

#ifdef TEXT_INTERNAL_TRACE
#error "app can see TEXT_INTERNAL_TRACE, which is a private matter of text"
#endif

#if __has_include("fill.hpp")
#error "app can see fill.hpp, a private header in text/src"
#endif

int main() { std::cout << report::line("tea", 4, text::Width{7}) << '\n'; }
