// default_args: What you don't say
//
// A parameter can have a default value. Callers who are happy with it leave the
// argument out:
//
//     void brew(std::string drink, int sugar = 0, bool milk = false);
//
//     brew("coffee");             // no sugar, no milk
//     brew("coffee", 2);          // two sugars, no milk
//     brew("coffee", 0, true);    // to say `milk`, you also have to say `sugar`
//
// Arguments are matched from left to right. So everything after the first default
// needs a default as well, and the values that callers change most often should
// come first.
//
// YOUR TASK: main uses `banner` in five ways, but the function insists on all of its
// arguments, and its parameters are in an unlucky order. Change the parameter list
// of `banner`: normally the border is '*' and the text has 1 space on each side.
// Don't change main or the body of `banner`, and don't write a second function. The
// output should be
//
//     * Welcome *
//     # Sale #
//     !   Fire   !
//     *Tiny*
//     * Bye *
//
// Check it:  ./cppling check default_args
// Stuck?     ./cppling hint default_args

#include <iostream>
#include <string>

void banner(int spaces, char border, const std::string& text) {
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
