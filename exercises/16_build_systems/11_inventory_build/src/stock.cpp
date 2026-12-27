#include "inventory/stock.hpp"

namespace inventory {

void Stock::add(const std::string& name, int count, Money price) {
    Item& item = items_[name];
    item.count += count;
    item.price = price;
}

bool Stock::remove(const std::string& name, int count) {
    auto it = items_.find(name);
    if (it == items_.end() || it->second.count < count) return false;
    it->second.count -= count;
    if (it->second.count == 0) items_.erase(it);
    return true;
}

Money Stock::value() const {
    Money sum;
    for (const auto& [name, item] : items_) sum.cents += item.price.cents * item.count;
    return sum;
}

}  // namespace inventory
