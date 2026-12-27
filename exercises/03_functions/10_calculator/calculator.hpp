// calculator: Checkpoint: the pocket calculator
//
// This project uses the whole chapter: structs as results, overloads, default arguments,
// references and functions as arguments. The header is finished. It tells you what each
// function has to do, and so it is the plan for your work in calculator.cpp.
//
// Reading a calculation such as "2 + 3" from a text works like reading from std::cin:
//
//     std::istringstream in{"7 apples"};
//     int n{0};
//     std::string word;
//     in >> n >> word;            // 7 and "apples"
//     if (in >> n) { ... }        // a reading works as a condition: false if it failed
//
// YOUR TASK: write the five functions in calculator.cpp, from top to bottom. The later
// ones can use the earlier ones. Don't change this header.
//
// Check it:  ./cppling check calculator
// Stuck?     ./cppling hint calculator

#pragma once

#include <functional>
#include <string>
#include <vector>

// The result of a calculation. If ok is false, it went wrong, and value is 0.
struct Result {
    bool ok{false};
    double value{0.0};
};

// Calculates `left op right` for the operators + - * and /.
// Not ok: any other operator, and dividing by 0.
Result apply(double left, char op, double right);

// Calculates a whole line, such as "2 + 3 * 4". Numbers and operators are separated by
// spaces. Like a cheap pocket calculator it goes strictly from left to right, so this
// example gives 20.
// A single number is a valid calculation. Not ok: an empty text, a calculation that ends
// with an operator ("3 +"), something that isn't a number ("3 + x"), and every step
// that isn't ok.
Result calculate(const std::string& line);

// A number as text, rounded to `digits` digits after the point: show(2.5) is "2.50",
// show(7.0, 0) is "7" and show(1.0, 3) is "1.000".
// (In a format pattern, the number of digits can be a value too: "{:.{}f}" takes first
// the number and then the digits.)
std::string show(double value, int digits = 2);

// "= 2.50" if the calculation is ok, otherwise "error".
std::string show(const Result& result);

// Calls f with from, from + step, from + 2 * step and so on, as long as the number is not
// greater than `to`, and collects what f returns. step is at least 1.
//     table(square, 1, 4) is {1, 4, 9, 16}
//     table(square, 0, 5, 2) is {0, 4, 16}
std::vector<double> table(const std::function<double(double)>& f, int from, int to, int step = 1);
