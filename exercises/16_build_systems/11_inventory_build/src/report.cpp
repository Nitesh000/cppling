#include "inventory/report.hpp"

#include "layout.hpp"

namespace inventory {

std::string report(const Stock& stock) {
    std::string out;
    for (const auto& [name, item] : stock.items())
        out += std::to_string(item.count) + layout::separator + name + " at " + to_string(item.price) + "\n";
    return out + "total: " + to_string(stock.value()) + "\n";
}

}  // namespace inventory
