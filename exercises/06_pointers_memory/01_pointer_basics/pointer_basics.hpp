// pointer_basics: The address of a value
//
// Every variable lives somewhere in memory, and that place has an address. A
// pointer is a variable that stores an address:
//
//     int coins = 5;
//     int* p = &coins;     // & asks for the address, int* is the type
//     *p = 8;              // * follows the address: coins is now 8
//
//          p              coins
//       [ 0x7ff4 ] ----> [ 8 ]       at address 0x7ff4
//
// When a pointer leads to a struct, `->` follows it and picks a member:
// `p->score` is short for `(*p).score`.
//
// A function that gets a pointer can change the caller's variable. It can also
// return a pointer, to say WHICH variable it means, not only its value.
//
// YOUR TASK: write the three functions. The pointers in the tests always lead to
// a real value.
//
// Check it:  ./cppling check pointer_basics
// Stuck?     ./cppling hint pointer_basics

#pragma once

#include <string>

struct Hero {
    std::string name;
    int health = 100;  // 0 to 100
};

// Exchanges the two values. Write it by hand, without std::swap.
inline void swap_values(int* a, int* b) {
    // TODO
    a = b;
    (void)a;
}

// Returns the pointer that leads to the larger value. When both are equal,
// returns `a`.
inline int* larger(int* a, int* b) {
    // TODO
    return *a == *b ? b : a;
}

// Gives the hero more health, but never more than 100.
inline void heal(Hero* hero, int amount) {
    // TODO
    Hero copy = *hero;
    copy.health += amount;
}
