// hello: solution

#include <iostream>

int main() {
    // The compiler reported the missing semicolon at the end of this line. It
    // often notices only when it reads the next word, so look one line up too.
    std::cout << "Hello, C++!" << '\n';

    // `cout` lives in the namespace `std`. You will see `using namespace std;`
    // in many tutorials: it removes the prefix, but pulls in thousands of names
    // that can clash with yours. This course always writes `std::`.
    std::cout << "Let's build something fast." << '\n';
}
