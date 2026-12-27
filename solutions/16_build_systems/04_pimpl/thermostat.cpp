// pimpl: solution, part 2
#include "thermostat.hpp"

#include <utility>
#include <vector>

#include "vendor_sensor.hpp"

// Everything here can change without recompiling a single user. Libraries also
// use this to keep their binary interface (ABI) stable: new private members
// don't change sizeof(Thermostat), so old programs still work with a new .so.
//
// The price: one allocation per object and one extra jump per call. That is
// fine for a thermostat, and wrong for a Point in an inner loop.
struct Thermostat::Impl {
    std::string room;
    double target;
    VendorSensor sensor{};
    std::vector<double> history{};
};

Thermostat::Thermostat(std::string room, double target)
    : impl_(std::make_unique<Impl>(Impl{.room = std::move(room), .target = target})) {}

Thermostat::~Thermostat() = default;
Thermostat::Thermostat(Thermostat&&) noexcept = default;
Thermostat& Thermostat::operator=(Thermostat&&) noexcept = default;

const std::string& Thermostat::room() const { return impl_->room; }

void Thermostat::measure(double celsius) {
    impl_->sensor.raw = static_cast<int>(celsius * SENSOR_SCALE);
    impl_->history.push_back(static_cast<double>(impl_->sensor.raw) / SENSOR_SCALE);
}

bool Thermostat::heating() const {
    if (impl_->history.empty()) return false;
    double sum = 0;
    for (double value : impl_->history) sum += value;
    return sum / static_cast<double>(impl_->history.size()) < impl_->target;
}

int Thermostat::measurements() const { return static_cast<int>(impl_->history.size()); }
