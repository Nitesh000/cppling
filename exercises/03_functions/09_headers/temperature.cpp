#include "temperature.hpp"

double to_fahrenheit(double celsius) {
    return celsius * 9 / 5 + 32;
}

double to_celsius(int fahrenheit) {
    return (fahrenheit - 32) * 5 / 9;
}
