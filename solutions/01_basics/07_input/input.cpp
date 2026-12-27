// input: solution

#include <iostream>
#include <string>

int main() {
    // A std::string starts empty on its own. Only simple types such as int and
    // double hold garbage when they get no first value.
    std::string name;
    int born{0};
    std::string city;

    // A full name contains spaces, so we need the whole line.
    std::getline(std::cin, name);
    std::cin >> born;

    // After `>> born` the newline is still waiting. std::ws throws it away.
    // Another way is to read every line with getline and turn the text into a
    // number with std::stoi. Many people prefer that, because mixing the two
    // styles is where the trap comes from.
    std::getline(std::cin >> std::ws, city);

    // Real programs also check whether reading worked: `if (std::cin >> born)`.
    // You will be able to do that after the next chapter.
    std::cout << "Name: " << name << '\n';
    std::cout << "City: " << city << '\n';
    std::cout << "Age in 2000: " << 2000 - born << '\n';
}
