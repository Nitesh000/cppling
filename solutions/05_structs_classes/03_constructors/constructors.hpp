// constructors: solution

#pragma once

#include <string>

class Ticket {
public:
    // A constructor can hand over to another one of the same class. That is
    // called delegating, and the rules exist in one place only.
    explicit Ticket(int number) : Ticket(number, "any") {}

    // Even without const members, professionals prefer the list: assigning in
    // the body first creates an empty string and then overwrites it.
    Ticket(int number, const std::string& seat) : number_(number), seat_(seat) {}

    int number() const { return number_; }
    const std::string& seat() const { return seat_; }

private:
    const int number_;
    std::string seat_;
};

class Room {
public:
    // Computing from the parameters (`width * length`) would also cure the bug,
    // whatever the order below. The best code does both: write the list in the
    // order of the declarations, and depend on it as little as possible.
    Room(int width, int length) : width_(width), length_(length), area_(width * length) {}

    int width() const { return width_; }
    int length() const { return length_; }
    int area() const { return area_; }

private:
    int width_;
    int length_;
    // area_ used to be first, so it was computed from two members that didn't
    // have a value yet. Compilers warn about this: -Wreorder, part of -Wall.
    int area_;
};
