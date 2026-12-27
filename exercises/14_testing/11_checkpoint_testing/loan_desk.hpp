#pragma once

#include <algorithm>
#include <chrono>
#include <functional>
#include <map>
#include <stdexcept>
#include <string>
#include <utility>

using Today = std::function<std::chrono::sys_days()>;

class Notifier {
public:
    virtual ~Notifier() = default;
    virtual void notify(const std::string& member, const std::string& text) = 0;
};

// The desk of a library.
//
//   borrow       A loan lasts 14 days. Throws std::invalid_argument when the book is
//                lent already, or when the member has 3 books.
//   give_back    Returns the fee in cents: 20 for each day after the due date, but at
//                most 500. Returning on the due date costs nothing. Throws
//                std::out_of_range if the book isn't lent.
//   extend       Moves the due date by 7 days, counted from the old due date. Works
//                once per loan, and only if the loan isn't overdue: otherwise returns
//                false and changes nothing. Throws std::out_of_range if it isn't lent.
//   remind       Sends one message to the member for each loan that is due tomorrow
//                ("<book> is due tomorrow") or overdue ("<book> is overdue"). Returns
//                the number of messages.
class LoanDesk {
public:
    LoanDesk(Today today, Notifier& notifier) : today_(std::move(today)), notifier_(notifier) {}

    void borrow(const std::string& member, const std::string& book) {
        if (loans_.contains(book)) throw std::invalid_argument("lent already: " + book);
        if (books_of(member) >= 3) throw std::invalid_argument("too many books: " + member);
        loans_[book] = Loan{member, today_() + std::chrono::days(14), false};
    }

    int give_back(const std::string& book) {
        const Loan loan = loans_.at(book);
        loans_.erase(book);
        const int late = days_late(loan);
        return std::min(late * 20, 500);
    }

    bool extend(const std::string& book) {
        Loan& loan = loans_.at(book);
        if (loan.extended || days_late(loan) > 0) return false;
        loan.due += std::chrono::days(7);
        loan.extended = true;
        return true;
    }

    int remind() {
        int sent = 0;
        for (const auto& [book, loan] : loans_) {
            if (days_late(loan) > 0) {
                notifier_.notify(loan.member, book + " is overdue");
                ++sent;
            } else if (loan.due - today_() == std::chrono::days(1)) {
                notifier_.notify(loan.member, book + " is due tomorrow");
                ++sent;
            }
        }
        return sent;
    }

    int books_of(const std::string& member) const {
        return static_cast<int>(std::ranges::count_if(loans_, [&](const auto& l) { return l.second.member == member; }));
    }

private:
    struct Loan {
        std::string member;
        std::chrono::sys_days due;
        bool extended = false;
    };

    int days_late(const Loan& loan) const {
        return std::max(0, static_cast<int>((today_() - loan.due).count()));
    }

    Today today_;
    Notifier& notifier_;
    std::map<std::string, Loan> loans_;
};
