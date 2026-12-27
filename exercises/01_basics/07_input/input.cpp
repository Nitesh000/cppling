// input: Listening to the user
//
// std::cin reads what somebody types:
//
//     int age{0};
//     std::cin >> age;                 // skips spaces and newlines, then reads a number
//
//     std::string line;
//     std::getline(std::cin, line);    // reads a whole line, with its spaces
//
// `>>` into a std::string reads one word only. And there is a famous trap: `>>`
// stops right after the number and leaves the end of that line unread. A
// getline that follows finds this rest and returns an empty line. The cure is
// std::ws, which skips waiting spaces and newlines first:
//
//     std::getline(std::cin >> std::ws, line);
//
// YOUR TASK: the user types a full name, a year of birth and a city, on a line
// each. (The checker types for you.) Read them, so that this input
//
//     Grace Hopper
//     1906
//     New York City
//
// leads to this output:
//
//     Name: Grace Hopper
//     City: New York City
//     Age in 2000: 94
//
// Check it:  ./cppling check input
// Stuck?     ./cppling hint input

#include <iostream>
#include <string>

int main() {
    std::string name;
    int born{0};
    std::string city;

    std::cin >> name;
    // TODO: read the year and the city

    std::cout << "Name: " << name << '\n';
    std::cout << "City: " << city << '\n';
    std::cout << "Age in 2000: " << 2000 - born << '\n';
}
