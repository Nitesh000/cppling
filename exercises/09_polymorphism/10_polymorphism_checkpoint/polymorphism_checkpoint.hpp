// polymorphism_checkpoint: Checkpoint: the smart home
//
// Checkpoint! A house full of devices reacts to events. Both kinds of
// polymorphism have their place in it:
//
//   - The kinds of EVENTS are fixed, so they are a std::variant.
//   - New kinds of DEVICES appear all the time, so they share an interface.
//
//     Event ──► Home ──► Lamp
//                   ├──► Heater
//                   └──► Group ──► Lamp        a Group is a Device that
//                             └──► Heater      contains other devices
//
// YOUR TASK:
//   1. Lamp: is off at first. Motion in its own room switches it on, but only
//      at night: from 20:00 (hour >= 20) or before 6:00 (hour < 6). The lamp
//      learns the hour from Tick events. Until the first Tick it is 12. A Tick
//      with a daytime hour switches it off. Status: "lamp kitchen: on" / "off".
//   2. Heater: a Temperature in its own room below `target` switches it on. At
//      or above `target` switches it off. Status: "heater bath: on" / "off".
//   3. Group passes each event on to all its devices, in order. Its status is
//      "name [status, status]", and "name []" if it is empty.
//   4. Home owns devices. `add` creates a device in place and returns a
//      reference to it. `report` returns one status per line. `count_on` counts
//      all lamps and heaters that are on, also those inside groups, using the
//      virtual function count_on of Device.
// You may add members and helper types. Use override wherever it fits.
//
// Check it:  ./cppling check polymorphism_checkpoint
// Stuck?     ./cppling hint polymorphism_checkpoint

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

    void handle(const Event& event) override { (void)event; }  // TODO
    std::string status() const override { return room_; }      // TODO
    int count_on() const override { return 0; }                // TODO

private:
    std::string room_;
};

class Heater : public Device {
public:
    Heater(std::string room, double target) : room_(std::move(room)), target_(target) {}

    void handle(const Event& event) override { (void)event; }  // TODO
    std::string status() const override { return room_; }      // TODO
    int count_on() const override { return 0; }                // TODO

private:
    std::string room_;
    [[maybe_unused]] double target_;
};

class Group : public Device {
public:
    explicit Group(std::string name) : name_(std::move(name)) {}

    // Puts the device into the group and returns the group, for chains like
    // group.with(...).with(...).
    Group& with(std::unique_ptr<Device> device) {
        // TODO
        (void)device;
        return *this;
    }

    void handle(const Event& event) override { (void)event; }  // TODO
    std::string status() const override { return name_; }      // TODO
    int count_on() const override { return 0; }                // TODO

private:
    std::string name_;
};

class Home {
public:
    // home.add<Lamp>("kitchen") creates a Lamp with these arguments, stores it
    // and returns it.
    template <class D, class... Args>
    D& add(Args&&... args) {
        // TODO: the home should own the device. This version only leaks it.
        return *new D(std::forward<Args>(args)...);
    }

    void send(const Event& event) {
        // TODO
        (void)event;
    }

    std::string report() const { return ""; }  // TODO
    int count_on() const { return 0; }         // TODO
};
