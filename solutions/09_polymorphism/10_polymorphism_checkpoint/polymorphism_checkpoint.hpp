// polymorphism_checkpoint: solution

#pragma once

#include <memory>
#include <string>
#include <utility>
#include <variant>
#include <vector>

struct Motion {
    std::string room;
};
struct Temperature {
    std::string room;
    double degrees;
};
struct Tick {
    int hour;  // 0 to 23
};
using Event = std::variant<Motion, Temperature, Tick>;

template <class... Fs>
struct overloaded : Fs... {
    using Fs::operator()...;
};

class Device {
public:
    virtual ~Device() = default;
    virtual void handle(const Event& event) = 0;
    virtual std::string status() const = 0;
    virtual int count_on() const = 0;
};

class Lamp : public Device {
public:
    explicit Lamp(std::string room) : room_(std::move(room)) {}

    void handle(const Event& event) override {
        std::visit(overloaded{
                       [&](const Motion& m) {
                           if (m.room == room_ && night()) on_ = true;
                       },
                       [&](const Tick& t) {
                           hour_ = t.hour;
                           if (!night()) on_ = false;
                       },
                       // Written out instead of `[](const auto&) {}`: if a new
                       // kind of event comes, we want to be asked about it.
                       [](const Temperature&) {},
                   },
                   event);
    }
    std::string status() const override { return "lamp " + room_ + (on_ ? ": on" : ": off"); }
    int count_on() const override { return on_ ? 1 : 0; }

private:
    bool night() const { return hour_ >= 20 || hour_ < 6; }

    std::string room_;
    int hour_ = 12;
    bool on_ = false;
};

class Heater : public Device {
public:
    Heater(std::string room, double target) : room_(std::move(room)), target_(target) {}

    // Only one kind of event is interesting here, so get_if is shorter than a
    // visit. The price: the compiler won't remind us of new kinds.
    void handle(const Event& event) override {
        if (const auto* t = std::get_if<Temperature>(&event); t && t->room == room_) on_ = t->degrees < target_;
    }
    std::string status() const override { return "heater " + room_ + (on_ ? ": on" : ": off"); }
    int count_on() const override { return on_ ? 1 : 0; }

private:
    std::string room_;
    double target_;
    bool on_ = false;
};
// Lamp and Heater look alike. A common base class "Switchable" is tempting, but
// inheritance only to share code ties classes together. Two short classes are
// easier to change than a clever hierarchy.

// The "composite" pattern: a group of devices is a device. Groups in groups work
// without a single extra line.
class Group : public Device {
public:
    explicit Group(std::string name) : name_(std::move(name)) {}

    Group& with(std::unique_ptr<Device> device) {
        devices_.push_back(std::move(device));
        return *this;
    }

    void handle(const Event& event) override {
        for (const auto& d : devices_) d->handle(event);
    }
    std::string status() const override {
        std::string out;
        for (const auto& d : devices_) out += (out.empty() ? "" : ", ") + d->status();
        return name_ + " [" + out + "]";
    }
    int count_on() const override {
        int sum = 0;
        for (const auto& d : devices_) sum += d->count_on();
        return sum;
    }

private:
    std::string name_;
    std::vector<std::unique_ptr<Device>> devices_;
};

class Home {
public:
    // Take the reference before the pointer is moved away and turns into a
    // unique_ptr<Device>, which no longer knows about D.
    template <class D, class... Args>
    D& add(Args&&... args) {
        auto device = std::make_unique<D>(std::forward<Args>(args)...);
        D& ref = *device;
        devices_.push_back(std::move(device));
        return ref;
    }

    void send(const Event& event) {
        for (const auto& d : devices_) d->handle(event);
    }

    std::string report() const {
        std::string out;
        for (const auto& d : devices_) out += d->status() + "\n";
        return out;
    }

    int count_on() const {
        int sum = 0;
        for (const auto& d : devices_) sum += d->count_on();
        return sum;
    }

private:
    std::vector<std::unique_ptr<Device>> devices_;
};
