#include "thermostat.hpp"

#include <utility>

Thermostat::Thermostat(std::string room, double target) : room_(std::move(room)), target_(target) {}

const std::string& Thermostat::room() const { return room_; }

void Thermostat::measure(double celsius) {
    sensor_.raw = static_cast<int>(celsius * SENSOR_SCALE);
    history_.push_back(static_cast<double>(sensor_.raw) / SENSOR_SCALE);
}

bool Thermostat::heating() const {
    if (history_.empty()) return false;
    double sum = 0;
    for (double value : history_) sum += value;
    return sum / static_cast<double>(history_.size()) < target_;
}

int Thermostat::measurements() const { return static_cast<int>(history_.size()); }
