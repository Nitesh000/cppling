// linked_list: Checkpoint: the treasure hunt
//
// Checkpoint! In a treasure hunt, each note tells you where the next one is. A
// linked list works the same way: every node has a value and a pointer to the
// next node. The last one points at nothing.
//
//     head_
//       |
//       v
//     [ 3 | next ] ---> [ 7 | next ] ---> [ 9 | nullptr ]
//
// Adding at the front takes a new node and two pointers, however long the list
// is. A walk through the list looks like this:
//
//     for (Node* n = head_; n != nullptr; n = n->next) { ... n->value ... }
//
// The nodes live on the heap, so the list must delete each of them once. A
// function with the name `~List` is the destructor: it runs by itself when a list
// disappears, and is the right place for that. The next chapter is all about it.
//
// Two lines with `= delete` forbid copying. A copied list would have the same
// nodes, and both lists would delete them.
//
// YOUR TASK: write the methods. Create nodes with `new Node(value, next)`. Don't
// use a std::vector inside the list. Always think about three cases: the empty
// list, the first node, and the last node. And draw the arrows on paper!
//
// Check it:  ./cppling check linked_list
// Stuck?     ./cppling hint linked_list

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
        // TODO: delete all nodes
    }

    // Adds a value at the start.
    void push_front(int value) {
        // TODO
        (void)value;
    }

    // Adds a value at the end.
    void push_back(int value) {
        // TODO
        (void)value;
    }

    std::size_t size() const {
        // TODO
        return 0;
    }

    // Returns the first node with this value, or nullptr.
    const Node* find(int value) const {
        // TODO
        (void)value;
        return head_;
    }

    // Removes the first node with this value. Returns false when there is none.
    bool remove(int value) {
        // TODO
        (void)value;
        return false;
    }

    // Turns the list around: 3 7 9 becomes 9 7 3. Only redirect the pointers,
    // don't create nodes and don't copy values.
    void reverse() {
        // TODO
    }

    // Returns the values from first to last.
    std::vector<int> values() const {
        // TODO
        return {};
    }

private:
    Node* head_ = nullptr;
};
