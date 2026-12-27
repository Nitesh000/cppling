// linked_list: solution

#pragma once

#include <cstddef>
#include <vector>

#include "node.hpp"

class List {
public:
    List() = default;
    List(const List&) = delete;
    List& operator=(const List&) = delete;

    ~List() {
        while (head_ != nullptr) {
            // Remember the next node BEFORE deleting this one. After the
            // delete, `next` is gone together with the node.
            Node* next = head_->next;
            delete head_;
            head_ = next;
        }
    }

    // The right side is evaluated first: the new node gets the old head as its
    // next, and then becomes the head. An empty list needs no special case.
    void push_front(int value) { head_ = new Node(value, head_); }

    void push_back(int value) {
        Node* node = new Node(value, nullptr);
        if (head_ == nullptr) {
            head_ = node;
            return;
        }
        // Stop AT the last node, not behind it: ask for n->next.
        Node* last = head_;
        while (last->next != nullptr) last = last->next;
        last->next = node;
        // This walk makes push_back slow in long lists. Real lists remember the
        // last node in a second member, `tail_`.
    }

    std::size_t size() const {
        std::size_t count = 0;
        for (const Node* n = head_; n != nullptr; n = n->next) ++count;
        return count;
    }

    const Node* find(int value) const {
        for (const Node* n = head_; n != nullptr; n = n->next) {
            if (n->value == value) return n;
        }
        return nullptr;
    }

    bool remove(int value) {
        // `link` leads to the arrow that leads to the current node: first head_,
        // later the `next` of the node before. So the first node isn't special.
        for (Node** link = &head_; *link != nullptr; link = &(*link)->next) {
            if ((*link)->value != value) continue;
            Node* node = *link;
            *link = node->next;  // lead the arrow around the node
            delete node;
            return true;
        }
        return false;
        // The common alternative keeps a pointer `previous`, and has an extra
        // `if` for the case that the node is the first one.
    }

    void reverse() {
        // Take the nodes off the old list one by one, and put each in front of
        // the new one.
        Node* reversed = nullptr;
        while (head_ != nullptr) {
            Node* next = head_->next;
            head_->next = reversed;
            reversed = head_;
            head_ = next;
        }
        head_ = reversed;
    }

    std::vector<int> values() const {
        std::vector<int> result;
        for (const Node* n = head_; n != nullptr; n = n->next) result.push_back(n->value);
        return result;
    }

private:
    Node* head_ = nullptr;
};

// The standard library has std::forward_list (this one) and std::list (with
// arrows in both directions). Professionals rarely use them: following arrows
// through memory is slow, and std::vector wins nearly every race. But the same
// technique builds trees, graphs and hash tables.
