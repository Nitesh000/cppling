// pointer_basics: solution

#pragma once

#include <algorithm>
#include <string>

struct Hero {
    std::string name;
    int health = 100;
};

inline void swap_values(int* a, int* b) {
    // `a = b` would only redirect our own copy of the address. With the star in
    // front, we change the value at that address.
    const int old = *a;  // remember it, or it is lost in the next line
    *a = *b;
    *b = old;
}

inline int* larger(int* a, int* b) {
    // Compare the values (*a), but return an address (a). `a < b` without stars
    // would compare the addresses, which says nothing about the values.
    return *b > *a ? b : a;
}

inline void heal(Hero* hero, int amount) { hero->health = std::min(hero->health + amount, 100); }

// In modern C++, all three would rather take references (int&, Hero&): the call
// looks simpler, and a reference always leads to something. Pointers are used
// when "nothing" is possible, when the target changes, and to talk to C code.
