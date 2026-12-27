// ticket_machine: Bug hunt: everybody is number 1
//
// Normally each object has its own members. A `static` member exists only once
// and belongs to the class, so all objects share it:
//
//     class Star {
//     public:
//         Star() { ++count_; }
//         static int count() { return count_; }   // called as Star::count()
//     private:
//         inline static int count_ = 0;           // one for all stars
//     };
//
// (`inline` allows you to write the starting value right here.)
//
// The other topic is enums. The values of a plain `enum` are little more than
// numbers: the compiler lets you mix up two different enums. The values of an
// `enum class` only compare with their own kind, and you write their full name:
//
//     enum class Size { small, large };
//     Size s = Size::small;
//
// The museum has a new ticket machine, and there are complaints. All visitors
// are number 1, and some pay the wrong price.
//
// YOUR TASK:
//   1. Tickets are numbered 1, 2, 3 and so on, one row for all of them. issued()
//      returns how many were made so far, and works without a ticket.
//   2. Turn both enums into an `enum class`. The compiler then points at the
//      price bug by itself.
//
// Check it:  ./cppling check ticket_machine
// Stuck?     ./cppling hint ticket_machine

#pragma once

enum Visitor { child, adult, senior };
enum Weekday { monday, tuesday, wednesday, thursday, friday, saturday, sunday };

class Ticket {
public:
    Ticket() {
        ++issued_;
        number_ = issued_;
    }

    int number() const { return number_; }
    int issued() const { return issued_; }

private:
    int issued_ = 0;
    int number_ = 0;
};

// Children never pay. Everybody else pays 12, or 15 on Saturday and Sunday. On
// Tuesday, seniors pay 6.
inline int price(Visitor visitor, Weekday day) {
    if (visitor == child) return 0;
    if (visitor == tuesday) return 6;
    if (day == saturday || day == sunday) return 15;
    return 12;
}
