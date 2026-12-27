#pragma once

#include <map>
#include <string>

#include "inventory/money.hpp"

namespace inventory {

struct Item {
    int count = 0;
    Money price;
};

class Stock {
public:
    void add(const std::string& name, int count, Money price);
    bool remove(const std::string& name, int count);  // false if there aren't enough
    Money value() const;
    const std::map<std::string, Item>& items() const { return items_; }

private:
    std::map<std::string, Item> items_;
};

}  // namespace inventory
