// crtp: solution

#pragma once

#include <string>

template <typename Derived>
class Sensor {
public:
    std::string report() {
        ++readings_;
        // Safe, because *this always is a Derived: see the constructor below.
        // No check at run time, and the compiler can inline raw() and unit().
        const auto& self = static_cast<const Derived&>(*this);
        return std::to_string(self.raw()) + " " + self.unit() + " (from " + std::to_string(readings_) +
               (readings_ == 1 ? " reading)" : " readings)");
    }

    // Sensor<Thermometer> and Sensor<Barometer> are different classes, so each
    // has its own static variable.
    static int alive() { return alive_; }

private:
    // Private, with Derived as the only friend. This catches a typical mistake:
    // class Barometer : public Sensor<Thermometer> doesn't compile, instead of
    // casting to the wrong class.
    friend Derived;
    Sensor() { ++alive_; }
    Sensor(const Sensor& other) : readings_(other.readings_) { ++alive_; }
    Sensor& operator=(const Sensor&) = default;
    // Not virtual, and nobody outside can delete a Sensor<X>* by accident.
    ~Sensor() { --alive_; }

    int readings_ = 0;
    static inline int alive_ = 0;
};

class Thermometer : public Sensor<Thermometer> {
public:
    explicit Thermometer(int celsius) : celsius_(celsius) {}
    int raw() const { return celsius_; }
    std::string unit() const { return "C"; }

private:
    int celsius_;
};

class Barometer : public Sensor<Barometer> {
public:
    explicit Barometer(int pressure) : pressure_(pressure) {}
    int raw() const { return pressure_; }
    std::string unit() const { return "hPa"; }

private:
    int pressure_;
};

// C++23 has "deducing this" (GCC 14, Clang 18). `report` gets the real object as
// a parameter, without a cast and without a template class:
//     std::string report(this auto& self) { ... self.raw() ... }
// The separate counters would still need a base class for each kind.
