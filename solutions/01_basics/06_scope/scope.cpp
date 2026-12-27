// scope: solution

#include <iostream>

int main() {
    const int budget{50};
    int spent{0};

    {
        // The type in `int spent{...}` created a second variable, and the outer
        // one stayed 0. A new name for the new thing makes that impossible.
        const int coffee{3};
        const int bread{5};
        const int breakfast{coffee + bread};
        std::cout << "Breakfast: " << breakfast << '\n';
        spent = spent + breakfast;  // no type: this is the outer variable
    }

    {
        const int soup{6};
        const int pizza{9};
        const int lunch{soup + pizza};
        std::cout << "Lunch: " << lunch << '\n';
        spent = spent + lunch;
    }

    // Small scopes are good: coffee and soup can't be mixed up down here,
    // because they no longer exist. The compiler can also warn about hidden
    // variables. The option is -Wshadow, and many companies switch it on.
    std::cout << "Spent: " << spent << '\n';
    std::cout << "Left: " << budget - spent << '\n';
}
