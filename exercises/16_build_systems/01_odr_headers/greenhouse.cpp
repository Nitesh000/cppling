#include "rooms.hpp"
#include "temperature.hpp"

bool too_cold_for_tomatoes(double fahrenheit) { return to_celsius(fahrenheit) < 10; }

const int* counter_seen_by_greenhouse() { return &conversions; }
