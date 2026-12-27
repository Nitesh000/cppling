// pimpl: Hide the engine room
//
// Private members are not secret: they stand in the header, so everybody who
// uses the class also gets the headers of its members. Here that is a vendor's
// SDK. When it changes, hundreds of files recompile, and its macros leak.
//
// The pimpl idiom ("pointer to implementation") moves all private data into a
// struct that only the .cpp file knows:
//
//     // car.hpp                          // car.cpp
//     class Car {                         struct Car::Impl { V8Engine e; };
//         struct Impl;                    Car::~Car() = default;
//         std::unique_ptr<Impl> impl_;
//     };
//
// One trap: unique_ptr must see the whole Impl to delete it. So the destructor
// and the move operations are DECLARED here and DEFINED in the .cpp file.
//
// YOUR TASK: refactor thermostat.hpp and thermostat.cpp.
// - Whoever includes thermostat.hpp doesn't get vendor_sensor.hpp.
// - The only data member is one std::unique_ptr.
// - The public functions keep working. A Thermostat can be moved, not copied.
//
// Check it:  ./cppling check pimpl
// Stuck?     ./cppling hint pimpl
#pragma once

#include <string>
#include <vector>

#include "vendor_sensor.hpp"

class Thermostat {
public:
    Thermostat(std::string room, double target);

    const std::string& room() const;
    void measure(double celsius);  // feeds one value into the sensor
    bool heating() const;          // true if the average is below the target
    int measurements() const;

private:
    std::string room_;
    double target_;
    VendorSensor sensor_;
    std::vector<double> history_;
};
