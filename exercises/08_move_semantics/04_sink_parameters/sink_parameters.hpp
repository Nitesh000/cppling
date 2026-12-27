// sink_parameters: Read it or keep it?
//
// How should a function take its parameters? Ask one question: does it only
// READ the value, or does it KEEP it?
//
//     void print(const Cake& c);     // reads: a const reference, no copy
//
//     void store(Cake c) {           // keeps: by value, and then
//         shelf_ = std::move(c);     // moved to its place
//     }
//
// Why by value? The CALLER decides then what it costs:
//
//     store(cake);               // one copy: the caller wants to keep its cake
//     store(std::move(cake));    // no copy at all
//     store(bake());             // no copy at all
//
// With `const Cake&` the function has to copy, even from a temporary that
// nobody needs any more.
//
// YOUR TASK: AddressBook is right, but it copies far too much. Text (in
// text.hpp) counts its copies. Get rid of the needless ones:
//   - Contact and AddressBook::add: no copy for temporaries and moved values,
//     exactly one copy for each variable the caller keeps.
//   - find and has_tag only look: no copies. longest may copy its result once.
//   - The behaviour stays the same. You may change parameter and return types.
//
// Check it:  ./cppling check sink_parameters
// Stuck?     ./cppling hint sink_parameters

#pragma once

#include <cstddef>
#include <utility>
#include <vector>

#include "text.hpp"

class Contact {
public:
    Contact(const Text& name, const Text& mail) : name_(name), mail_(mail) {}

    Text name() const { return name_; }
    Text mail() const { return mail_; }

    void add_tag(const Text& tag) { tags_.push_back(tag); }

    bool has_tag(Text tag) const {
        for (auto t : tags_)
            if (t == tag) return true;
        return false;
    }

private:
    Text name_;
    Text mail_;
    std::vector<Text> tags_;
};

class AddressBook {
public:
    void add(const Contact& contact) { contacts_.push_back(contact); }

    // The contact with this name, or nullptr.
    const Contact* find(Text name) const {
        for (std::size_t i = 0; i < contacts_.size(); ++i) {
            auto c = contacts_[i];
            if (c.name() == name) return &contacts_[i];
        }
        return nullptr;
    }

    // The longest name in the book, empty if there is none.
    Text longest() const {
        Text best;
        for (auto c : contacts_)
            if (c.name().str().size() > best.str().size()) best = c.name();
        return best;
    }

private:
    std::vector<Contact> contacts_;
};
