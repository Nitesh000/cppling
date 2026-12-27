#include "units/length.hpp"

namespace units {

Metres from_feet(double feet) { return {feet * 0.3048}; }

}  // namespace units
