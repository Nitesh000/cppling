// crtp: A base class that knows its children
//
// A virtual function is chosen at run time. That costs a hidden pointer in each
// object, and often prevents optimisations. If every type is known at compile
// time, there is another way: the base class is a template, and the derived
// class passes itself as the argument.
//
//     template <typename Derived>
//     class Greeter {
//     public:
//         void greet() const {
//             const auto& self = static_cast<const Derived&>(*this);
//             std::cout << "Hello, I am " << self.name() << '\n';
//         }
//     };
//
//     class Robot : public Greeter<Robot> {
//     public:
//         std::string name() const { return "R2"; }
//     };
//
// It looks like a circle, but works: member functions of a template are only
// generated when they are called, and by then Robot is complete. This is the
// "curiously recurring template pattern", CRTP. You get functions added to your
// class without virtual. The price: Robot and other Greeters have no common base
// class any more, so they can't share one std::vector.
//
// YOUR TASK: this code works with a virtual function, and has a second problem:
// all sensors share one counter. Rebuild it with CRTP:
//   - Sensor becomes a template. Nothing is virtual any more.
//   - Thermometer and Barometer derive from it and only have `raw()`, `unit()`
//     and their data.
//   - report() works as before: "21 C (from 1 reading)".
//   - alive() counts the living objects of each kind separately.
//     Thermometer::alive() doesn't change when a Barometer is created. Copies
//     count as well.
//
// Check it:  ./cppling check crtp
// Stuck?     ./cppling hint crtp

#pragma once

#include <string>

class Sensor {
public:
    Sensor() { ++alive_; }
    Sensor(const Sensor& other) : readings_(other.readings_) { ++alive_; }
    Sensor& operator=(const Sensor&) = default;
    virtual ~Sensor() { --alive_; }

    virtual int raw() const = 0;
    virtual std::string unit() const = 0;

    // Reads the sensor and describes the result.
    std::string report() {
        ++readings_;
        return std::to_string(raw()) + " " + unit() + " (from " + std::to_string(readings_) +
               (readings_ == 1 ? " reading)" : " readings)");
    }

    static int alive() { return alive_; }

private:
    int readings_ = 0;
    static inline int alive_ = 0;
};

class Thermometer : public Sensor {
public:
    explicit Thermometer(int celsius) : celsius_(celsius) {}
    int raw() const override { return celsius_; }
    std::string unit() const override { return "C"; }

private:
    int celsius_;
};

class Barometer : public Sensor {
public:
    explicit Barometer(int pressure) : pressure_(pressure) {}
    int raw() const override { return pressure_; }
    std::string unit() const override { return "hPa"; }

private:
    int pressure_;
};
