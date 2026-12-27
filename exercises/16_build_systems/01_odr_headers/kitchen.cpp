#include "rooms.hpp"
#include "temperature.hpp"

double oven_dial_in_fahrenheit(double celsius) { return to_fahrenheit(celsius); }

const int* counter_seen_by_kitchen() { return &conversions; }
