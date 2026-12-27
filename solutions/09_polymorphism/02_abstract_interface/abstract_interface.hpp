// abstract_interface: solution

#pragma once

#include <memory>
#include <numbers>
#include <stdexcept>
#include <string>
#include <vector>

class Shape {
public:
    virtual ~Shape() = default;
    virtual double area() const = 0;
    virtual std::string name() const = 0;
};

class Circle : public Shape {
public:
    // Check in the constructor, and no invalid circle can ever exist.
    explicit Circle(double radius) : radius_(radius) {
        if (radius < 0) throw std::invalid_argument("a circle needs a radius of at least 0");
    }
    double radius() const { return radius_; }

    double area() const override { return std::numbers::pi * radius_ * radius_; }
    std::string name() const override { return "circle"; }

private:
    double radius_;
};

class Rectangle : public Shape {
public:
    Rectangle(double width, double height) : width_(width), height_(height) {
        if (width < 0 || height < 0) throw std::invalid_argument("a rectangle needs sizes of at least 0");
    }
    double width() const { return width_; }
    double height() const { return height_; }

    double area() const override { return width_ * height_; }
    std::string name() const override { return "rectangle"; }

private:
    double width_;
    double height_;
};

using Shapes = std::vector<std::unique_ptr<Shape>>;

// A "factory": the only place that knows all concrete classes. A
// unique_ptr<Circle> turns into a unique_ptr<Shape> by itself.
inline std::unique_ptr<Shape> make_shape(const std::string& name, const std::vector<double>& sizes) {
    if (name == "circle" && sizes.size() == 1) return std::make_unique<Circle>(sizes[0]);
    if (name == "rectangle" && sizes.size() == 2) return std::make_unique<Rectangle>(sizes[0], sizes[1]);
    throw std::invalid_argument("can't make '" + name + "' from " + std::to_string(sizes.size()) + " sizes");
}

// These two never change when somebody adds a Triangle. That is the point of an
// interface: old code can use new types.
inline double total_area(const Shapes& shapes) {
    double sum = 0;
    for (const auto& s : shapes) sum += s->area();
    return sum;
}

inline const Shape* largest(const Shapes& shapes) {
    const Shape* best = nullptr;
    for (const auto& s : shapes)
        if (!best || s->area() > best->area()) best = s.get();
    return best;
}
