// The code under test. It is correct, so you don't need to change it.
#pragma once

#include <string>
#include <vector>

class Garage {
public:
    explicit Garage(int places) : places_(places) {}

    // Lets a car in. Returns false when the garage is full or when a car with
    // this number plate is already inside.
    bool enter(const std::string& plate) {
        if (free_places() == 0) return false;
        if (is_inside(plate)) return false;
        cars_.push_back(plate);
        return true;
    }

    // Lets a car out. Returns false when it isn't inside.
    bool leave(const std::string& plate) {
        for (auto it = cars_.begin(); it != cars_.end(); ++it) {
            if (*it == plate) {
                cars_.erase(it);
                return true;
            }
        }
        return false;
    }

    bool is_inside(const std::string& plate) const {
        for (const std::string& car : cars_) {
            if (car == plate) return true;
        }
        return false;
    }

    int free_places() const { return places_ - static_cast<int>(cars_.size()); }

private:
    int places_;
    std::vector<std::string> cars_;
};
