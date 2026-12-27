// pimpl: solution
#pragma once

#include <memory>
#include <string>

class Thermostat {
public:
    Thermostat(std::string room, double target);

    // Declared here, defined in the .cpp file, because only there Impl is a
    // complete type. Forget the destructor, and every user gets the famous
    // error "invalid application of sizeof to an incomplete type".
    ~Thermostat();
    Thermostat(Thermostat&&) noexcept;
    Thermostat& operator=(Thermostat&&) noexcept;
    // unique_ptr can't be copied, so the class can't either: nothing to write.

    const std::string& room() const;
    void measure(double celsius);
    bool heating() const;
    int measurements() const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
