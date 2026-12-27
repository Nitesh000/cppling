// auto_const: solution

#include <iostream>

int main() {
    // Many teams make everything const unless it has to change. A reader then
    // knows at once which few variables to watch. For values known while
    // compiling, `constexpr` is even stronger: you will meet it later.
    const int seats{60};

    // This one changes, so it can't be const.
    int booked{30};
    booked = booked + 15;  // a school class gets on

    // The line that added seats is gone: const had caught a real mistake.

    // `auto` needs a first value, otherwise there is nothing to work the type
    // out from. So we create the variable where its value is known. That is good
    // style with every type, and now it can be const too.
    const auto free_seats = seats - booked;

    std::cout << "Seats: " << seats << '\n';
    std::cout << "Booked: " << booked << '\n';
    std::cout << "Free: " << free_seats << '\n';
}
