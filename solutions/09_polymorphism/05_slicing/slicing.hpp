// slicing: solution

#pragma once

#include <memory>
#include <string>
#include <utility>
#include <vector>

class Employee {
public:
    Employee(std::string name, int salary) : name_(std::move(name)), salary_(salary) {}
    virtual ~Employee() = default;

    const std::string& name() const { return name_; }
    void raise(int amount) { salary_ += amount; }

    virtual int pay() const { return salary_; }
    virtual std::string title() const { return "employee"; }

    // The "virtual copy constructor". Every derived class must override it. If
    // one forgets, its objects are sliced again. A pure virtual clone in an
    // abstract base makes the compiler check that for direct children.
    virtual std::unique_ptr<Employee> clone() const { return std::make_unique<Employee>(*this); }

private:
    std::string name_;
    int salary_;
};

class Manager : public Employee {
public:
    Manager(std::string name, int salary, int bonus) : Employee(std::move(name), salary), bonus_(bonus) {}

    int pay() const override { return Employee::pay() + bonus_; }
    std::string title() const override { return "manager"; }
    std::unique_ptr<Employee> clone() const override { return std::make_unique<Manager>(*this); }

private:
    int bonus_;
};

// "Ada (manager)"
// Polymorphic objects always travel by reference or pointer.
inline std::string badge(const Employee& e) {
    return e.name() + " (" + e.title() + ")";
}

class Company {
public:
    // Stores a copy of the employee.
    void hire(const Employee& e) { staff_.push_back(e.clone()); }

    int total_pay() const {
        int sum = 0;
        for (const auto& e : staff_) sum += e->pay();
        return sum;
    }

    std::vector<std::string> badges() const {
        std::vector<std::string> out;
        for (const auto& e : staff_) out.push_back(badge(*e));
        return out;
    }

private:
    // Not std::vector<Employee>: that has room for the Employee part only.
    std::vector<std::unique_ptr<Employee>> staff_;
};

// Many teams make slicing impossible: base classes are abstract, or their copy
// functions are protected or deleted (Core Guidelines C.67). Another way out is
// not to use inheritance here at all: see std::variant, two exercises ahead.
