// virtual_functions: solution

#pragma once

#include <string>
#include <vector>

class Instrument {
public:
    // `virtual` belongs into the base class: it decides what may be replaced.
    virtual std::string sound() const { return "..."; }
    virtual int loudness() const { return 1; }

    // Every class that is made for inheritance needs this line. A later
    // exercise in this chapter shows what happens without it.
    virtual ~Instrument() = default;
};

class Violin : public Instrument {
public:
    // loudness isn't mentioned here, so the version of Instrument is used.
    std::string sound() const override { return "fiddle"; }
};

class Drum : public Instrument {
public:
    std::string sound() const override { return "boom"; }
    int loudness() const override { return 5; }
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

// What does it cost? Each object carries one hidden pointer to the table of its
// class (the "vtable"), and each call looks up the function there. That takes
// about a nanosecond. The bigger price is that the compiler often can't inline
// the call. This matters in tight inner loops and nearly nowhere else.
