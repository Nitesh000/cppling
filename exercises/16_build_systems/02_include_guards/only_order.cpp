// This file includes only one header, twice.
#include "order.hpp"
#include "order.hpp"

Order gift() { return {"mug", Money{0}, nullptr}; }
