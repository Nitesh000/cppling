// Written in 2009 by somebody who left. It is used by the ticket machines, and it
// can't be asked what it is supposed to do. Don't change it: test it.
#pragma once

#include <string>

// age in years, zones 1 or more, time in minutes after midnight
inline int fare(int age, int zones, int time, const std::string& card) {
    int r = 0;
    if (age < 6) return 0;
    r = 200 + (zones - 1) * 90;
    if (zones > 4) r = 500;
    if (age < 15 || age >= 65) r = r / 2;
    bool peak = time >= 420 && time < 540;
    if (peak && age >= 15) r += 50;
    if (card == "GOLD") {
        r = r * 75 / 100;
    } else if (card == "CITY") {
        if (zones == 1) r = 0;
        else r -= 200;
    }
    if (r > 0 && r < 100) r = 100;
    return r - r % 5;
}
