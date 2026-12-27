// abstract_interface: A promise without a body
//
// What is the area of "a shape"? There is no answer until you know which shape.
// Such a function gets no body, only `= 0`. It is "pure virtual":
//
//     class Animal {
//     public:
//         virtual ~Animal() = default;
//         virtual std::string voice() const = 0;
//     };
//
// Now Animal is abstract: nobody can create a plain Animal, and each derived
// class must provide a voice. A class with nothing but pure virtual functions is
// called an interface. It says WHAT something can do, and not how.
//
// Different shapes have different sizes, so a container can't hold them
// directly. It holds pointers: std::vector<std::unique_ptr<Shape>>.
//
// YOUR TASK:
//   1. Make Shape abstract: both functions become pure virtual.
//   2. Finish Circle and Rectangle. Circle needs std::numbers::pi. They throw
//      std::invalid_argument for negative sizes.
//   3. make_shape("circle", {2}) and make_shape("rectangle", {3, 4}) create the
//      right shape. For any other name, or a wrong count of sizes, it throws
//      std::invalid_argument.
//   4. total_area adds up all areas. largest returns the shape with the biggest
//      area (the first one if several are equal), or nullptr for an empty list.
//
// Check it:  ./cppling check abstract_interface
// Stuck?     ./cppling hint abstract_interface

#pragma once

#include <memory>
#include <numbers>
#include <stdexcept>
#include <string>
#include <vector>

class Shape {
public:
    virtual ~Shape() = default;
    virtual double area() const { return 0; }
    virtual std::string name() const { return ""; }
};

class Circle : public Shape {
public:
    explicit Circle(double radius) : radius_(radius) {}
    double radius() const { return radius_; }

    // TODO: area, and "circle" as the name

private:
    double radius_;
};

class Rectangle : public Shape {
public:
    Rectangle(double width, double height) : width_(width), height_(height) {}
    double width() const { return width_; }
    double height() const { return height_; }

    // TODO: area, and "rectangle" as the name

private:
    double width_;
    double height_;
};

using Shapes = std::vector<std::unique_ptr<Shape>>;

inline std::unique_ptr<Shape> make_shape(const std::string& name, const std::vector<double>& sizes) {
    // TODO
    (void)name;
    (void)sizes;
    return nullptr;
}

inline double total_area(const Shapes& shapes) {
    // TODO
    (void)shapes;
    return 0;
}

inline const Shape* largest(const Shapes& shapes) {
    // TODO
    (void)shapes;
    return nullptr;
}
