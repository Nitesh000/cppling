#include <string>

struct Money {
    int cents = 0;
};

std::string to_text(Money m);
