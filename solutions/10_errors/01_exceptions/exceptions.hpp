// exceptions: solution

#pragma once

#include <cstddef>
#include <stdexcept>
#include <string>

inline int parse_seats(const std::string& text) {
    std::size_t used = 0;
    // stoi already throws the right types for "abc", "" and huge numbers.
    // There is no need to catch them here: we could not do anything useful.
    int seats = std::stoi(text, &used);

    // stoi stops at the first character it doesn't understand, without
    // complaining. Forgetting this check is a very common bug.
    if (used != text.size()) throw std::invalid_argument("not a whole number: " + text);

    // A good message contains the value that caused the problem.
    if (seats < 1 || seats > 8) throw std::out_of_range("seats must be 1 to 8, not " + text);
    return seats;
}

inline std::string book(const std::string& text) {
    try {
        int seats = parse_seats(text);
        return "booked " + std::to_string(seats) + (seats == 1 ? " seat" : " seats");
    } catch (const std::invalid_argument&) {
        // No name for the exception: we only need to know its type.
        return "please type a number";
    } catch (const std::out_of_range&) {
        return "you can book 1 to 8 seats";
    }
    // There is no `catch (...)`. An error we did not expect, such as running
    // out of memory, should not be reported as a typing mistake.
}
