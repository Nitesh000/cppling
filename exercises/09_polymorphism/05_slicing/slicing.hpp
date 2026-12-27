// slicing: Bug hunt: the manager without a bonus
//
// A variable of type Employee has room for an Employee and for nothing more.
// What happens if you copy a Manager into it? The Employee part is copied, and
// the rest is cut off. This is called slicing:
//
//     Manager m:   [ name, salary | bonus ]
//                        │ copy      ✂
//     Employee e:  [ name, salary ]              it is no Manager any more
//
// No error, no warning. Virtual functions don't help, since the copy really is
// a plain Employee. It happens with parameters by value, with containers of
// base objects, and with assignments.
//
// To copy an object without knowing its real type, ask the object itself. The
// usual name for such a virtual function is `clone`:
//
//     std::unique_ptr<Pet> clone() const override {
//         return std::make_unique<Dog>(*this);     // written in Dog
//     }
//
// YOUR TASK: managers get no bonus, and their badges are wrong. Repair it.
//   - `badge` and `Company::hire` can still be called as before, and hire still
//     stores a copy: later changes to the original don't matter.
//   - Copying a whole Company isn't needed.
//
// Check it:  ./cppling check slicing
// Stuck?     ./cppling hint slicing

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

private:
    std::string name_;
    int salary_;
};

class Manager : public Employee {
public:
    Manager(std::string name, int salary, int bonus) : Employee(std::move(name), salary), bonus_(bonus) {}

    int pay() const override { return Employee::pay() + bonus_; }
    std::string title() const override { return "manager"; }

private:
    int bonus_;
};

// "Ada (manager)"
inline std::string badge(Employee e) {
    return e.name() + " (" + e.title() + ")";
}

class Company {
public:
    // Stores a copy of the employee.
    void hire(const Employee& e) { staff_.push_back(e); }

    int total_pay() const {
        int sum = 0;
        for (const auto& e : staff_) sum += e.pay();
        return sum;
    }

    std::vector<std::string> badges() const {
        std::vector<std::string> out;
        for (const auto& e : staff_) out.push_back(badge(e));
        return out;
    }

private:
    std::vector<Employee> staff_;
};
