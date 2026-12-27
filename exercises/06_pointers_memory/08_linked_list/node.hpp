// One link of the chain. It counts how many exist, so that the tests can see
// forgotten ones. You don't need to change this file.
#pragma once

struct Node {
    int value;
    Node* next;

    inline static int alive = 0;

    Node(int v, Node* n) : value(v), next(n) { ++alive; }
    Node(const Node&) = delete;             // nodes can't be copied
    Node& operator=(const Node&) = delete;
    ~Node() { --alive; }
};
