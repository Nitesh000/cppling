// fallthrough: solution

#pragma once

#include <string>

inline int price(char button) {
    int cents{0};
    switch (button) {
        // Several labels in a row, with nothing between them, share one piece of
        // code. That is normal and needs no [[fallthrough]].
        case 'a':
        case 'A': cents = 100; break;
        case 'b':
        case 'B': cents = 180; break;
        case 'c':
        case 'C': cents = 220; break;
        // The last case needs no break. Some people write one anyway, so that
        // nobody forgets it when another case is added below.
        default: cents = 0;
    }
    return cents;
    // `case 'a': case 'A': return 100;` would be even safer: with return, there
    // is no break to forget.
}

inline std::string benefits(int level) {
    std::string text;
    switch (level) {
        // Here falling through is the idea: level 3 collects everything below it.
        // The attribute shows that it isn't an accident. GCC warns about the
        // others with -Wextra (-Wimplicit-fallthrough).
        case 3: text += "free coffee, "; [[fallthrough]];
        case 2: text += "10% off, "; [[fallthrough]];
        case 1: text += "newsletter"; break;
        default: text = "nothing";
    }
    return text;
}
