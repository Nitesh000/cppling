#pragma once

#include <string>

#include "inventory/money.hpp"
#include "inventory/stock.hpp"

namespace inventory {

std::string report(const Stock& stock);

}  // namespace inventory
