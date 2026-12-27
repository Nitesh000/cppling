// dispatch_quiz: Quiz: who answers the call?
//
// Choosing the function that belongs to the real object is called "dynamic
// dispatch". It has a few corners where even experienced people guess wrong:
//
//   - functions that aren't virtual,
//   - objects that are only half built,
//   - default arguments,
//   - and calls that name a class explicitly, like `Base::hello()`.
//
// Think of what the compiler knows and what only the running program knows.
//
// YOUR TASK: write into each answer what the function returns, or for question 5
// what `story` contains. Change only the answers.
//
// Check it:  ./cppling check dispatch_quiz
// Stuck?     ./cppling hint dispatch_quiz

#pragma once

#include <memory>
#include <string>
#include <string_view>

class Animal {
public:
    virtual ~Animal() = default;
    virtual std::string voice() const { return "hm"; }
    std::string kind() const { return "animal"; }               // not virtual
    std::string twice() const { return voice() + voice(); }     // not virtual
    virtual std::string eat(std::string food = "grass") const { return "animal:" + food; }
};

class Cat : public Animal {
public:
    std::string voice() const override { return "miau"; }
    std::string kind() const { return "cat"; }
    std::string eat(std::string food = "fish") const override { return "cat:" + food; }
};

class Kitten : public Cat {
public:
    std::string voice() const override { return "mi-" + Cat::voice(); }
};

// ---------------------------------------------------------------- question 1
inline std::string question1() {
    Cat cat;
    const Animal& a = cat;
    return a.voice() + "," + a.kind();
}
inline constexpr std::string_view answer1 = "?";

// ---------------------------------------------------------------- question 2
inline std::string question2() {
    Cat cat;
    const Animal& a = cat;
    return a.twice();
}
inline constexpr std::string_view answer2 = "?";

// ---------------------------------------------------------------- question 3
inline std::string question3() {
    const std::unique_ptr<Cat> c = std::make_unique<Kitten>();
    return c->voice() + "," + c->kind();
}
inline constexpr std::string_view answer3 = "?";

// ---------------------------------------------------------------- question 4
inline std::string question4() {
    Cat cat;
    const Animal& a = cat;
    return a.eat();
}
inline constexpr std::string_view answer4 = "?";

// ---------------------------------------------------------------- question 5
inline std::string story;

class Base {
public:
    Base() { hello(); }
    virtual ~Base() { hello(); }
    virtual void hello() { story += "B"; }
};
class Derived : public Base {
public:
    Derived() { hello(); }
    ~Derived() override { hello(); }
    void hello() override { story += "D"; }
};

inline std::string question5() {
    story.clear();
    {
        Derived d;
    }
    return story;
}
inline constexpr std::string_view answer5 = "?";
