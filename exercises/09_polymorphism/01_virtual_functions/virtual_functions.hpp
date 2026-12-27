// virtual_functions: Every instrument, one conductor
//
// A class can inherit from another one: `class Violin : public Instrument`. A
// Violin IS an Instrument then, so a function that takes `const Instrument&`
// accepts violins, drums, and types nobody has written yet.
//
// But which function runs when you call play() through that reference? By
// default the compiler decides, and it only sees "Instrument". The keyword
// `virtual` says: look at the REAL object while the program runs.
//
//     class Vehicle {
//     public:
//         virtual int wheels() const { return 4; }
//     };
//     class Bicycle : public Vehicle {
//     public:
//         int wheels() const override { return 2; }
//     };
//
// `override` in the derived class means "this replaces a virtual function of my
// base", and the compiler checks that it is true. Always write it.
//
// YOUR TASK: the whole orchestra goes "...". Repair the classes so that each
// instrument plays its own sound. Leave the functions `solo` and `concert` as
// they are.
//
// Check it:  ./cppling check virtual_functions
// Stuck?     ./cppling hint virtual_functions

#pragma once

#include <string>
#include <vector>

class Instrument {
public:
    std::string sound() const { return "..."; }
    int loudness() const { return 1; }
};

class Violin : public Instrument {
public:
    std::string sound() const { return "fiddle"; }
};

class Drum : public Instrument {
public:
    std::string sound() const { return "boom"; }
    int loudness() const { return 5; }
};

// Plays one instrument, twice.
inline std::string solo(const Instrument& i) {
    return i.sound() + " " + i.sound();
}

// Plays only the instruments that are at least this loud.
inline std::string concert(const std::vector<const Instrument*>& all, int min_loudness) {
    std::string out;
    for (const Instrument* i : all) {
        if (i->loudness() < min_loudness) continue;
        if (!out.empty()) out += " ";
        out += i->sound();
    }
    return out;
}
