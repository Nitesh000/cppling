// variables: solution

#include <iostream>
#include <string>

int main() {
    std::string player{"Mia"};

    // A new variable needs a type. `int lives = 3;` is equally correct. The
    // braces have one advantage: they refuse values that don't fit, which you
    // will see in a moment in the exercise `narrowing`.
    int lives{3};

    // Without a first value, reading `speed` is undefined behaviour: the program
    // might print 0, garbage, or something different every day. Professionals
    // give every variable a value on the line where it is created.
    double speed{1.5};
    int score{100};

    std::cout << "Player: " << player << '\n';
    std::cout << "Lives: " << lives << '\n';
    std::cout << "Speed: " << speed << '\n';
    std::cout << "Score: " << score << '\n';

    // No type here: `score` exists already, we only store a new value.
    // The short form `score += 50;` means the same.
    score = score + 50;
    std::cout << "Score after the bonus: " << score << '\n';
}
