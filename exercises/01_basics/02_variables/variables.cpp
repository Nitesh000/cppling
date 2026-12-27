// variables: Boxes with names
//
// A variable is a box with a name, a type and a value. The type says what fits
// into the box and never changes. The value can change as often as you like:
//
//     int apples{4};             // a new box for whole numbers, holding 4
//     double weight{0.25};       // a number with a fraction
//     std::string fruit{"pear"}; // text
//     apples = 7;                // no type here: the box exists, only its value changes
//
// The braces give the box its first value. `int apples = 4;` works as well and is
// just as common. Always give a first value: a plain `int apples;` holds garbage.
//
// YOUR TASK: three things about the variables are wrong. Repair them, so the
// program prints exactly this. The speed starts at 1.5, and the last score is
// calculated by the program, not typed in by you.
//
//     Player: Mia
//     Lives: 3
//     Speed: 1.5
//     Score: 100
//     Score after the bonus: 150
//
// Check it:  ./cppling check variables
// Stuck?     ./cppling hint variables

#include <iostream>
#include <string>

int main() {
    std::string player{"Mia"};
    lives = 3;
    double speed;
    int score{100};

    std::cout << "Player: " << player << '\n';
    std::cout << "Lives: " << lives << '\n';
    std::cout << "Speed: " << speed << '\n';
    std::cout << "Score: " << score << '\n';

    int score{score + 50};
    std::cout << "Score after the bonus: " << score << '\n';
}
