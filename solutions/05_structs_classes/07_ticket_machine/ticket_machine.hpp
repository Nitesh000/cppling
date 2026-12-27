// ticket_machine: solution

#pragma once

enum class Visitor { child, adult, senior };
enum class Weekday { monday, tuesday, wednesday, thursday, friday, saturday, sunday };

class Ticket {
public:
    // Before, every ticket brought its own counter, which started at 0. So all
    // of them counted to 1.
    Ticket() : number_(++issued_) {}

    int number() const { return number_; }

    // A static method has no object, so there is no `const` at its end.
    static int issued() { return issued_; }

private:
    inline static int issued_ = 0;
    int number_;
};

inline int price(Visitor visitor, Weekday day) {
    if (visitor == Visitor::child) return 0;
    // The old line compared a visitor with a weekday. As plain numbers, tuesday
    // and adult are both 1, so adults got the discount every day. Now such a
    // comparison doesn't compile.
    if (visitor == Visitor::senior && day == Weekday::tuesday) return 6;
    if (day == Weekday::saturday || day == Weekday::sunday) return 15;
    return 12;
}

// Be careful with static members in real programs. They are shared by everything,
// also by tests that run one after the other, and by threads. Often a small
// object that hands out the numbers is the better design:
//     class TicketMachine { Ticket next(); int issued_ = 0; };
// Then a museum with two entrances simply has two machines.
