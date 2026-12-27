#include "greeting.hpp"

#if __cplusplus <= 202002L
#error "greeting.cpp needs C++23, but the target asks for an older standard"
#endif

std::string greeting(const std::string& name) {
    std::string text = "Hello, " + name;
    if (text.contains('!')) return text;  // contains() is new in C++23
    return text + "!";
}
