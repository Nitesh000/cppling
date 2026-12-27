// crash_fingerprint: Ten thousand crashes, three bugs
//
// When your program crashes on the computer of a customer, you want to know it. A
// crash reporter (Sentry, Crashpad, Breakpad) sends the stack trace to your server:
//
//     #0 0x00007f3a1c2 in __GI_raise () from /lib/libc.so.6
//     #1 0x00007f3a1d9 in std::__throw_out_of_range(char const*) ()
//     #2 0x000055d01a4 in Cart::remove(int) (this=0x7ffc12, i=7) at src/cart.cpp:42
//     #3 0x000055d0200 in main () at src/main.cpp:9
//
// After a release you get ten thousand of them. How many different bugs are that?
// Reports with the same cause need the same FINGERPRINT. So leave out everything
// that changes from one crash to the next (addresses, values, line numbers after an
// unrelated edit), and the functions in which programs always end up when they die
// (abort, raise, throw helpers).
//
// YOUR TASK:
//   parse_frame(line)     the function of a line, or std::nullopt if the line isn't a
//                         frame. The form is: spaces, #number, perhaps
//                         "0x... in ", the name, " (", ... The name ends at the last
//                         " (" that is followed by the arguments of the CALL. It is
//                         the first " (" of the line that isn't inside of < > or ( )
//   normalize(function)   without the parameter types and without template arguments:
//                         "std::vector<int, A<int> >::at(unsigned long) const" is
//                         "std::vector::at". operator<, operator<<, operator-> and
//                         operator() keep their names
//   fingerprint(trace)    the first 3 frames that tell us something, as
//                         "Cart::remove|main". Not interesting: names that begin with
//                         "__" or "std::__", and abort, raise, std::terminate,
//                         std::rethrow_exception. "??" is not interesting either.
//                         If nothing is left: "unknown"
//   group(reports)        fingerprints with their number, the most frequent first, and
//                         in alphabetical order if the numbers are equal
//
// Check it:  ./cppling check crash_fingerprint
// Stuck?     ./cppling hint crash_fingerprint

#pragma once

#include <cstddef>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

inline std::optional<std::string> parse_frame(std::string_view line) {
    // TODO
    return std::nullopt;
}

inline std::string normalize(std::string_view function) {
    // TODO
    return std::string(function);
}

inline std::string fingerprint(const std::string& trace) {
    // TODO
    return "?";
}

inline std::vector<std::pair<std::string, int>> group(const std::vector<std::string>& reports) {
    // TODO
    return {};
}
