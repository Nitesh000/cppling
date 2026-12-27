// auto_const: Values that stay, types you don't write
//
// `const` promises that a variable never changes. The compiler then stops
// everybody who tries, including you, half a year from now:
//
//     const int legs{4};
//     legs = 5;                    // error: a dog has four legs
//
// `auto` lets the compiler work out the type from the first value:
//
//     auto age = 7;                // int
//     auto height = 1.82;          // double
//
// The type is still fixed for ever. You only don't have to spell it out.
//
// YOUR TASK: the program for this bus doesn't compile. Three rules:
//   - The bus has 60 seats, always. `seats` stays const, and it stays 60.
//   - The number of booked seats does change while the program runs.
//   - `free_seats` is still declared with `auto`.
// It should print
//
//     Seats: 60
//     Booked: 45
//     Free: 15
//
// Check it:  ./cppling check auto_const
// Stuck?     ./cppling hint auto_const

#include <iostream>

int main() {
    const int seats{60};
    const int booked{30};
    auto free_seats;

    booked = booked + 15;  // a school class gets on
    seats = seats + 15;
    free_seats = seats - booked;

    std::cout << "Seats: " << seats << '\n';
    std::cout << "Booked: " << booked << '\n';
    std::cout << "Free: " << free_seats << '\n';
}
