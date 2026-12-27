// constructors: Born ready
//
// A constructor has the name of the class and runs when an object is created.
// Its job: afterwards the object is complete and valid.
//
//     class Circle {
//     public:
//         explicit Circle(double r) : radius_(r) {}
//                                   ^^^^^^^^^^^^ member initialiser list
//     private:
//         double radius_;
//     };
//     Circle c{2.5};
//
// The list after the `:` creates the members with their first value. The body
// between { } runs later, when all members exist already. There you can only
// assign new values, and a `const` member never accepts a new value.
//
// Members are always created in the order in which the class DECLARES them, at
// the bottom. The order in the list doesn't matter.
//
// `explicit` on a constructor with one parameter forbids silent conversions.
// Without it, a function that wants a Circle would accept a plain 2.5.
//
// YOUR TASK: repair the two classes.
//   1. Ticket doesn't compile. Its number must stay const.
//   2. Room sometimes has a crazy area. Read about the order above. Room keeps
//      its three members, and area() keeps returning area_.
//   3. A number must not silently turn into a Ticket.
//
// Check it:  ./cppling check constructors
// Stuck?     ./cppling hint constructors

#pragma once

#include <string>

class Ticket {
public:
    // A ticket for any seat.
    Ticket(int number) {
        number_ = number;
        seat_ = "any";
    }

    // A ticket for one particular seat.
    Ticket(int number, const std::string& seat) {
        number_ = number;
        seat_ = seat;
    }

    int number() const { return number_; }
    const std::string& seat() const { return seat_; }

private:
    const int number_;
    std::string seat_;
};

class Room {
public:
    Room(int width, int length) : width_(width), length_(length), area_(width_ * length_) {}

    int width() const { return width_; }
    int length() const { return length_; }
    int area() const { return area_; }

private:
    int area_;
    int width_;
    int length_;
};
