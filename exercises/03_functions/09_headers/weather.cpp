#include "weather.hpp"

#include <format>

#include "temperature.hpp"

std::string forecast(int celsius) {
    return std::format("{} C, {}", celsius, is_freezing(celsius) ? "icy" : "fine");
}
