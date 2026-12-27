// scope: Bug hunt: the money that vanished
//
// A pair of braces { } makes a block. A variable lives from the line that creates
// it to the end of its block. Then it is gone:
//
//     {
//         int guests{4};
//     }
//     std::cout << guests;   // error: there is no `guests` here
//
// An inner block can see the variables of the blocks around it. It may also
// create its own variable with the same name. That one hides the outer
// variable until the block ends. This is called shadowing. It compiles
// without a complaint, and it is a popular place for bugs.
//
// YOUR TASK: the program adds up what a day costs. It compiles, but the total is
// wrong. Find out why and repair it. Keep the blocks, and let the program do
// the adding. It should print
//
//     Breakfast: 8
//     Lunch: 15
//     Spent: 23
//     Left: 27
//
// Check it:  ./cppling check scope
// Stuck?     ./cppling hint scope

#include <iostream>

int main() {
    const int budget{50};
    int spent{0};

    {
        int coffee{3};
        int bread{5};
        int spent{coffee + bread};
        std::cout << "Breakfast: " << spent << '\n';
    }

    {
        int soup{6};
        int pizza{9};
        int lunch{soup + pizza};
        std::cout << "Lunch: " << lunch << '\n';
        int spent{0};
        spent = spent + lunch;
    }

    std::cout << "Spent: " << spent << '\n';
    std::cout << "Left: " << budget - spent << '\n';
}
