#pragma once

#include <algorithm>
#include <stdexcept>
#include <vector>

// Collects temperatures in degrees Celsius.
class Thermometer {
public:
    // Throws std::invalid_argument below absolute zero (-273.15). Exactly absolute
    // zero is allowed.
    void add(double celsius) {
        if (celsius < -273.15) throw std::invalid_argument("colder than absolute zero");
        values_.push_back(celsius);
    }

    std::size_t count() const { return values_.size(); }

    // These three throw std::logic_error when there are no values.
    double average() const {
        require_values();
        double sum = 0;
        for (double v : values_) sum += v;
        return sum / static_cast<double>(values_.size());
    }

    double highest() const {
        require_values();
        return *std::max_element(values_.begin(), values_.end());
    }

    double lowest() const {
        require_values();
        return *std::min_element(values_.begin(), values_.end());
    }

    void reset() { values_.clear(); }

private:
    void require_values() const {
        if (values_.empty()) throw std::logic_error("no temperatures yet");
    }

    std::vector<double> values_;
};

inline double to_fahrenheit(double celsius) { return celsius * 9.0 / 5.0 + 32.0; }
