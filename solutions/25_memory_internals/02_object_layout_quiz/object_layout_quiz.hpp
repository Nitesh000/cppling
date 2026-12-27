// object_layout_quiz: solution

#pragma once

#include <memory>

struct Point {
    int x = 0;
    int y = 0;
    int sum() const { return x + y; }
    void move(int dx) { x += dx; }
};

struct Shape {
    virtual ~Shape() = default;
    virtual double area() const { return 0; }
    virtual void draw() const {}
    double scale = 1;
};

struct Circle : Shape {
    double area() const override { return 3 * radius * radius; }
    int radius = 1;
};

struct Readable {
    virtual ~Readable() = default;
    double read_position = 0;
};
struct Writable {
    virtual ~Writable() = default;
    double write_position = 0;
};
struct File : Readable, Writable {};

struct Log {  // no members
    void write(const char*) const {}
};
struct ServerWithMember {
    Log log;
    int port = 0;
};
struct ServerWithBase : Log {
    int port = 0;
};
struct ServerWithAttribute {
    [[no_unique_address]] Log log;
    int port = 0;
};

struct FreeWithFunctionPointer {
    void (*function)(int*);
    void operator()(int* p) const { function(p); }
};

// One hidden pointer per object, no matter how many virtual functions there are.
constexpr int question_1 = 8;   // functions are not part of the object
constexpr int question_2 = 16;  // vptr 8 + scale 8
constexpr int question_3 = 24;  // Shape 16 + radius 4 + padding 4
constexpr int question_4 = 1;   // the table belongs to the class, all objects share it

// Each base object brings its own vptr. A cast from File* to Writable* therefore changes the address! That is why you
// must use static_cast or dynamic_cast between classes, never reinterpret_cast: it would keep the address as it is.
constexpr int question_5 = 32;  // (vptr 8 + position 8) twice
constexpr int question_6 = 16;

// Empty classes are common: comparators, allocators, deleters, tags. As a member, each would cost 4 to 8 bytes with
// padding. The empty base optimisation, and since C++20 [[no_unique_address]], make them free. (MSVC ignores
// [[no_unique_address]] for compatibility, and offers [[msvc::no_unique_address]].)
constexpr int question_7 = 1;
constexpr int question_8 = 8;   // Log 1 + padding 3 + port 4
constexpr int question_9 = 4;
constexpr int question_10 = 4;

// A deleter type without members costs nothing. A function pointer as a deleter doubles the size, and the compiler can't
// inline the call. Prefer a small struct with operator() for your own deleters.
constexpr int question_11 = 8;
constexpr int question_12 = 16;
