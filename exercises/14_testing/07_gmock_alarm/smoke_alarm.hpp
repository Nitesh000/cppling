#pragma once

#include <string>

class Siren {
public:
    virtual ~Siren() = default;
    virtual void on() = 0;
    virtual void off() = 0;
};

class Phone {
public:
    virtual ~Phone() = default;
    // True if somebody answered.
    virtual bool call(const std::string& number, const std::string& message) = 0;
};

// Gets a smoke value every second.
//
//   - The third value in a row above 50 raises the alarm: the siren goes on, and
//     the fire brigade (112) is called with "fire at <address>".
//   - If nobody answers, it calls again, but at most 3 times in total.
//   - During an alarm nothing is switched on or called again.
//   - A value of 50 or less starts the count again, but doesn't end an alarm.
//   - reset() ends an alarm and switches the siren off. Without an alarm it does
//     nothing with the siren. Afterwards everything can start again.
class SmokeAlarm {
public:
    SmokeAlarm(Siren& siren, Phone& phone, std::string address)
        : siren_(siren), phone_(phone), address_(std::move(address)) {}

    void measured(int smoke) {
        if (smoke <= 50) {
            in_a_row_ = 0;
            return;
        }
        ++in_a_row_;
        if (in_a_row_ < 3 || alarm_) return;
        alarm_ = true;
        siren_.on();
        for (int attempt = 0; attempt < 3; ++attempt) {
            if (phone_.call("112", "fire at " + address_)) break;
        }
    }

    void reset() {
        if (alarm_) siren_.off();
        alarm_ = false;
        in_a_row_ = 0;
    }

private:
    Siren& siren_;
    Phone& phone_;
    std::string address_;
    int in_a_row_ = 0;
    bool alarm_ = false;
};
