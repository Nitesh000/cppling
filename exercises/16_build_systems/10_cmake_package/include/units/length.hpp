#pragma once

namespace units {

struct Metres {
    double value = 0;
};

Metres from_feet(double feet);

}  // namespace units
