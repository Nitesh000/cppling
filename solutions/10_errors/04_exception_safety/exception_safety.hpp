// exception_safety: solution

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

struct Label {
    std::string text;
    explicit Label(const std::string& address) : text("To: " + address) {
        if (address.empty()) throw std::invalid_argument("the address is empty");
    }
};

class Warehouse {
public:
    explicit Warehouse(std::map<std::string, int> stock) : stock_(std::move(stock)) {}

    std::string ship(const std::vector<Line>& order, const std::string& address) {
        if (busy_) throw std::logic_error("the warehouse is busy");
        // Problem 1: the flag stayed set. A guard resets it on every way out.
        BusyGuard guard(busy_);

        // Problem 2: the string made with `new` leaked. A normal local
        // variable cleans up after itself, and needs no `new` at all.
        std::string contents;

        // Problem 3: the stock changed before all checks were done. We work on
        // a copy. Copying costs something. With a huge stock you would check
        // everything first (adding up lines for the same item), then subtract.
        std::map<std::string, int> left = stock_;
        for (const Line& line : order) {
            auto found = left.find(line.item);
            if (found == left.end() || found->second < line.amount)
                throw std::runtime_error("not enough " + line.item);
            found->second -= line.amount;
            contents += std::to_string(line.amount) + " x " + line.item + "\n";
        }
        Label label(address);
        std::string parcel = label.text + "\n" + contents;

        // From here on nothing can throw. This is called the commit.
        stock_.swap(left);
        ++shipped_;
        return parcel;
    }

    int in_stock(const std::string& item) const {
        auto found = stock_.find(item);
        return found == stock_.end() ? 0 : found->second;
    }
    int shipped() const { return shipped_; }
    bool busy() const { return busy_; }

private:
    struct BusyGuard {
        bool& flag;
        explicit BusyGuard(bool& f) : flag(f) { flag = true; }
        ~BusyGuard() { flag = false; }
        BusyGuard(const BusyGuard&) = delete;
        BusyGuard& operator=(const BusyGuard&) = delete;
    };

    std::map<std::string, int> stock_;
    int shipped_ = 0;
    bool busy_ = false;
};
