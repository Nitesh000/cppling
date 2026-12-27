// default_args: solution

#include <iostream>
#include <string>

// The text comes first: every call needs it, so it has no default. Then the border,
// which callers change more often than the spaces.
//
// Alternatives: overloads (banner(text) calls banner(text, '*', 1)) do the same with
// more code. With many options, professionals prefer a struct, because a call
// such as banner("Fire", '!', 3, true, 0) tells the reader nothing.
//
// When a function is declared in a header and defined in a .cpp file, the defaults go
// into the declaration only, because that is what the callers see.
void banner(const std::string& text, char border = '*', int spaces = 1) {
    const std::string gap(spaces, ' ');  // as many spaces as `spaces` says
    std::cout << border << gap << text << gap << border << '\n';
}

int main() {
    banner("Welcome");
    banner("Sale", '#');
    banner("Fire", '!', 3);
    banner("Tiny", '*', 0);
    banner("Bye");
}
