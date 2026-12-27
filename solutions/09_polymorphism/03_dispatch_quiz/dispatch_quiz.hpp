// dispatch_quiz: solution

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
// voice is virtual: the object decides. kind isn't: the type of the reference
// decides. Cat::kind only "hides" the other one. Never redefine a function of
// the base that isn't virtual, as its result then depends on who looks.
inline std::string question1() {
    Cat cat;
    const Animal& a = cat;
    return a.voice() + "," + a.kind();
}
inline constexpr std::string_view answer1 = "miau,animal";

// ---------------------------------------------------------------- question 2
// Inside twice(), voice() is still a virtual call on the real object. This is a
// useful pattern: a fixed frame in the base, with steps the children replace.
inline std::string question2() {
    Cat cat;
    const Animal& a = cat;
    return a.twice();
}
inline constexpr std::string_view answer2 = "miaumiau";

// ---------------------------------------------------------------- question 3
// The most derived version runs. `Cat::voice()` with the class name switches
// dynamic dispatch off, and is how you reuse the version of your parent.
inline std::string question3() {
    const std::unique_ptr<Cat> c = std::make_unique<Kitten>();
    return c->voice() + "," + c->kind();
}
inline constexpr std::string_view answer3 = "mi-miau,cat";

// ---------------------------------------------------------------- question 4
// A famous trap! The compiler fills in default arguments, and it only sees
// Animal. The function itself is chosen at run time. So never change a default
// argument in an override. Best give virtual functions none at all.
inline std::string question4() {
    Cat cat;
    const Animal& a = cat;
    return a.eat();
}
inline constexpr std::string_view answer4 = "cat:grass";

// ---------------------------------------------------------------- question 5
// While Base's constructor runs there is no Derived yet, and during Base's
// destructor there is none any more. So virtual calls there reach only Base.
// Don't call virtual functions in constructors and destructors.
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
inline constexpr std::string_view answer5 = "BDDB";
