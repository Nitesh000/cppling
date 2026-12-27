// The ports of the order module. Not part of the task.
#pragma once

#include <map>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

struct Order {
    std::string id;
    std::string customer;
    std::string item;
    int quantity = 0;
    long price = 0;  // cents, for one piece
    bool operator==(const Order&) const = default;
};

struct Event {
    long number = 0;  // 1, 2, 3, ... in the order in which things happened
    std::string text;
    bool operator==(const Event&) const = default;
};

struct Stock {
    virtual ~Stock() = default;
    virtual bool reserve(const std::string& item, int quantity) = 0;  // false: not enough there
    virtual void release(const std::string& item, int quantity) = 0;
};

// Can throw std::runtime_error if the payment service is not reachable.
struct Payments {
    virtual ~Payments() = default;
    virtual bool charge(const std::string& customer, long cents) = 0;  // false: refused
    virtual void refund(const std::string& customer, long cents) = 0;
};

struct Store {
    virtual ~Store() = default;
    virtual std::optional<Order> find(const std::string& id) const = 0;
    // Saves both or nothing (one transaction). Can throw std::runtime_error.
    virtual void save(const Order& order, const std::string& event) = 0;
    // Events that weren't marked as sent yet, oldest first.
    virtual std::vector<Event> unsent() const = 0;
    virtual void mark_sent(long number) = 0;
};

// Can throw std::runtime_error.
struct Bus {
    virtual ~Bus() = default;
    virtual void publish(const Event& e) = 0;
};
