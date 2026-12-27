// sink_parameters: solution

#pragma once

#include <utility>
#include <vector>

#include "text.hpp"

class Contact {
public:
    // These are "sink" parameters: the object keeps them. By value and moved
    // costs one extra move compared with the perfect solution, which would be
    // two overloads (const Text& and Text&&) per parameter, so four
    // constructors here. Nearly everybody prefers the simple way.
    Contact(Text name, Text mail) : name_(std::move(name)), mail_(std::move(mail)) {}

    // Getters give a view of the member. The caller copies if it wants to.
    // The reference is valid as long as the contact lives.
    const Text& name() const { return name_; }
    const Text& mail() const { return mail_; }

    void add_tag(Text tag) { tags_.push_back(std::move(tag)); }

    bool has_tag(const Text& tag) const {
        // `const auto&` should be your default in a range-for. Plain `auto`
        // copies every element.
        for (const auto& t : tags_)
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
    // Contact has no special functions of its own (rule of zero), so it can be
    // moved, member by member.
    void add(Contact contact) { contacts_.push_back(std::move(contact)); }

    const Contact* find(const Text& name) const {
        for (const auto& c : contacts_)
            if (c.name() == name) return &c;
        return nullptr;
    }

    Text longest() const {
        // Remember WHERE the best one is, not a copy of it.
        const Contact* best = nullptr;
        for (const auto& c : contacts_)
            if (!best || c.name().str().size() > best->name().str().size()) best = &c;
        return best ? best->name() : Text();
    }

private:
    std::vector<Contact> contacts_;
};

// For small types (int, double, pointers, std::string_view) pass by value even
// if you only read. A reference would be no cheaper.
