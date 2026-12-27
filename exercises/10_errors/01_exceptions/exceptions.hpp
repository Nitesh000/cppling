// exceptions: When something goes wrong
//
// A function that cannot do its job can `throw` an exception. The function
// stops at once, and so do its callers, one after the other, until somebody
// catches the exception:
//
//     void open_door(int key) {
//         if (key != 42) throw std::runtime_error("wrong key");
//     }
//
//     try {
//         open_door(7);
//         std::cout << "welcome\n";              // skipped
//     } catch (const std::runtime_error& e) {    // always catch by const&
//         std::cout << e.what() << '\n';         // wrong key
//     }
//
// The standard library throws too. `std::stoi("abc")` throws
// `std::invalid_argument`, `std::stoi("99999999999")` throws
// `std::out_of_range`. Both are kinds of `std::exception`.
//
// YOUR TASK:
//   1. parse_seats turns text such as "3" into a number of cinema seats.
//      It throws std::invalid_argument when the text is not a whole number
//      ("abc", "", "3x"), and std::out_of_range when the number is not
//      between 1 and 8. A number too large for an int counts as out of range.
//   2. book never throws because of bad text. It returns
//        "booked 3 seats"               for good input ("booked 1 seat" for one)
//        "please type a number"         when the text is not a number
//        "you can book 1 to 8 seats"    when the number is out of range
//      Let it call parse_seats and catch what comes out.
//
// Check it:  ./cppling check exceptions
// Stuck?     ./cppling hint exceptions

#pragma once

#include <cstddef>
#include <stdexcept>
#include <string>

inline int parse_seats(const std::string& text) {
    // The second argument of std::stoi receives the number of characters it used.
    std::size_t used = 0;
    int seats = std::stoi(text, &used);
    // TODO: "3x" and numbers outside 1 to 8 are still accepted.
    return seats;
}

inline std::string book(const std::string& text) {
    // TODO: catch the two kinds of errors.
    int seats = parse_seats(text);
    return "booked " + std::to_string(seats) + " seats";
}
