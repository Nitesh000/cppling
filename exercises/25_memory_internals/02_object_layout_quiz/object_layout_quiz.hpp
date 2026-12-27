// object_layout_quiz: Quiz: what's inside an object?
//
// A member function takes no space in the object: it is ordinary code that gets the address of the object as a hidden
// argument. Virtual functions are different. Each class with virtual functions has one table with the addresses of its
// functions, the VTABLE. Each object starts with a hidden pointer to the table of its class:
//
//     Dog rex          vtable of Dog
//     [vptr] --------> [ &Dog::~Dog, &Dog::speak ]
//     [age ]                              ^
//                      animal->speak() reads the vptr, then calls through this entry
//
// So a virtual call costs two extra memory reads, and an object of a class with virtual functions is never trivially
// small. A derived object contains its base class object, followed by its own members. With several bases, it contains
// several base objects, one after the other.
//
// An empty class has size 1, but as a BASE class it may take no space at all. [[no_unique_address]] gives a member the
// same right. The standard library uses this a lot: std::unique_ptr with an ordinary deleter is as small as a pointer.
//
// YOUR TASK: predict the numbers for a 64-bit Linux or macOS machine, and fill in the constants at the end. An int
// takes 4 bytes, a pointer and a double take 8. Drawing the objects on paper helps.
//
// Check it:  ./cppling check object_layout_quiz
// Stuck?     ./cppling hint object_layout_quiz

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

constexpr int question_1 = 0;  // sizeof(Point)
constexpr int question_2 = 0;  // sizeof(Shape)
constexpr int question_3 = 0;  // sizeof(Circle)
constexpr int question_4 = 0;  // how many different vtables do 1000 Circle objects point to?
constexpr int question_5 = 0;  // sizeof(File)
constexpr int question_6 = 0;  // File f;  how many bytes lie between &f and static_cast<Writable*>(&f)?
constexpr int question_7 = 0;  // sizeof(Log)
constexpr int question_8 = 0;  // sizeof(ServerWithMember)
constexpr int question_9 = 0;  // sizeof(ServerWithBase)
constexpr int question_10 = 0;  // sizeof(ServerWithAttribute)
constexpr int question_11 = 0;  // sizeof(std::unique_ptr<int>)
constexpr int question_12 = 0;  // sizeof(std::unique_ptr<int, FreeWithFunctionPointer>)
