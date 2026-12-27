// exception_safety: Bug hunt: the half-shipped order
//
// Code that throws leaves the normal path. The question is what it leaves
// behind. Professionals use these names:
//
//     basic guarantee    nothing leaks, all objects are still usable
//     strong guarantee   it worked, or nothing has changed at all
//     nothrow guarantee  it never throws (destructors, swap, moves)
//
// The usual recipe for the strong guarantee: first do everything that can fail,
// on the side. Then make the change with steps that cannot fail.
//
//     std::vector<int> bigger = numbers;   // may throw, `numbers` is untouched
//     bigger.push_back(expensive());       // may throw, `numbers` is untouched
//     numbers.swap(bigger);                // cannot throw
//
// This warehouse works well as long as every order can be delivered. After an
// impossible order, strange things happen: goods are gone, the warehouse is
// "busy" for ever, and memory leaks.
//
// YOUR TASK: find the three problems and repair `ship`, so that it gives the
// strong guarantee. Don't change what a successful order does, nor the types
// of the exceptions. An order may contain the same item more than once.
//
// Check it:  ./cppling check exception_safety
// Stuck?     ./cppling hint exception_safety

#pragma once

#include <map>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

struct Line {
    std::string item;
    int amount;
};

// Prints an address label. Refuses an empty address.
struct Label {
    std::string text;
    explicit Label(const std::string& address) : text("To: " + address) {
        if (address.empty()) throw std::invalid_argument("the address is empty");
    }
};

class Warehouse {
public:
    explicit Warehouse(std::map<std::string, int> stock) : stock_(std::move(stock)) {}

    // Takes all items of an order out of the stock and returns the parcel's text.
    std::string ship(const std::vector<Line>& order, const std::string& address) {
        if (busy_) throw std::logic_error("the warehouse is busy");
        busy_ = true;

        std::string* contents = new std::string;
        for (const Line& line : order) {
            auto found = stock_.find(line.item);
            if (found == stock_.end() || found->second < line.amount)
                throw std::runtime_error("not enough " + line.item);
            found->second -= line.amount;
            *contents += std::to_string(line.amount) + " x " + line.item + "\n";
        }
        ++shipped_;

        Label label(address);
        std::string parcel = label.text + "\n" + *contents;
        delete contents;

        busy_ = false;
        return parcel;
    }

    int in_stock(const std::string& item) const {
        auto found = stock_.find(item);
        return found == stock_.end() ? 0 : found->second;
    }
    int shipped() const { return shipped_; }
    bool busy() const { return busy_; }

private:
    std::map<std::string, int> stock_;
    int shipped_ = 0;
    bool busy_ = false;
};
