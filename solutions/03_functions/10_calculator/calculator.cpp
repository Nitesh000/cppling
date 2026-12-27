// calculator: solution

#include "calculator.hpp"

#include <format>
#include <sstream>

Result apply(double left, char op, double right) {
    switch (op) {
        case '+': return {true, left + right};
        case '-': return {true, left - right};
        case '*': return {true, left * right};
        case '/':
            if (right == 0) {
                return {};  // the first values of the struct: not ok, 0
            }
            return {true, left / right};
        default: return {};
    }
    // Returning ok together with the value is simple and honest, but a caller can forget to
    // look at it. std::optional and std::expected, in chapter 10, make that harder.
}

Result calculate(const std::string& line) {
    std::istringstream in{line};

    Result result;
    if (!(in >> result.value)) {
        return {};
    }
    result.ok = true;

    // Each round reads one operator and one number. The loop ends when there is no further
    // operator, which is the normal end of the line.
    char op{' '};
    while (in >> op) {
        double number{0.0};
        if (!(in >> number)) {
            return {};  // an operator without a number behind it
        }
        result = apply(result.value, op, number);
        if (!result.ok) {
            return result;  // stop at once: the next step must not make it "ok" again
        }
    }
    return result;
    // For the real rules, * before +, you need a parser. You will write one later.
}

// The default (digits = 2) is in the header only. Repeating it here is an error.
std::string show(double value, int digits) {
    return std::format("{:.{}f}", value, digits);
}

// An overload that uses the other one, so the rounding exists only once.
std::string show(const Result& result) {
    if (!result.ok) {
        return "error";
    }
    return "= " + show(result.value);
}

std::vector<double> table(const std::function<double(double)>& f, int from, int to, int step) {
    std::vector<double> values;
    // The steps are ints on purpose. Counting with doubles (x += 0.1) adds up tiny errors,
    // and sometimes the last entry is missing.
    for (int x = from; x <= to; x += step) {
        values.push_back(f(x));
    }
    return values;
}
