// A doubly linked list like std::list, for own_list_tests. This version is correct. Read it, but don't change it.
//
// All nodes form a ring. One special link without a value, the sentinel, sits between the last and the first element.
// end() points to it. Thanks to the sentinel, no function needs a special case for an empty list.
//
//     +--> sentinel <--> [1] <--> [2] <--> [3] <--+
//     +-------------------------------------------+
#pragma once

#include <cstddef>
#include <initializer_list>
#include <iterator>
#include <utility>

template <class T>
class List {
    struct Link {
        Link* next = this;
        Link* previous = this;
    };
    struct Node : Link {
        explicit Node(T v) : value(std::move(v)) {}
        T value;
    };

public:
    class iterator {
    public:
        using value_type = T;
        using difference_type = std::ptrdiff_t;
        using reference = T&;
        using pointer = T*;
        using iterator_category = std::bidirectional_iterator_tag;

        iterator() = default;
        T& operator*() const { return static_cast<Node*>(link_)->value; }
        T* operator->() const { return &**this; }
        iterator& operator++() {
            link_ = link_->next;
            return *this;
        }
        iterator operator++(int) {
            auto old = *this;
            ++*this;
            return old;
        }
        iterator& operator--() {
            link_ = link_->previous;
            return *this;
        }
        iterator operator--(int) {
            auto old = *this;
            --*this;
            return old;
        }
        bool operator==(const iterator&) const = default;

    private:
        friend class List;
        explicit iterator(Link* l) : link_(l) {}
        Link* link_ = nullptr;
    };

    List() = default;
    List(std::initializer_list<T> values) {
        for (const T& v : values) push_back(v);
    }
    List(const List& other) {
        for (Link* l = other.sentinel_.next; l != &other.sentinel_; l = l->next) push_back(static_cast<Node*>(l)->value);
    }
    List(List&& other) noexcept { splice(end(), other); }
    List& operator=(List other) noexcept {
        clear();
        splice(end(), other);
        return *this;
    }
    ~List() { clear(); }

    iterator begin() { return iterator(sentinel_.next); }
    iterator end() { return iterator(&sentinel_); }
    std::size_t size() const { return size_; }
    bool empty() const { return size_ == 0; }

    void push_back(T value) { insert(end(), std::move(value)); }
    void push_front(T value) { insert(begin(), std::move(value)); }

    // Inserts in front of `where`. Returns the position of the new element.
    iterator insert(iterator where, T value) {
        Link* node = new Node(std::move(value));
        Link* after = where.link_;
        node->next = after;
        node->previous = after->previous;
        after->previous->next = node;
        after->previous = node;
        ++size_;
        return iterator(node);
    }

    // Returns the position behind the erased element.
    iterator erase(iterator where) {
        Link* dead = where.link_;
        Link* after = dead->next;
        dead->previous->next = after;
        after->previous = dead->previous;
        delete static_cast<Node*>(dead);
        --size_;
        return iterator(after);
    }

    // Moves all elements of `other` in front of `where`, without copying them. `other` is empty afterwards.
    void splice(iterator where, List& other) noexcept {
        if (other.empty()) return;
        Link* after = where.link_;
        Link* first = other.sentinel_.next;
        Link* last = other.sentinel_.previous;
        first->previous = after->previous;
        after->previous->next = first;
        last->next = after;
        after->previous = last;
        size_ += other.size_;
        other.size_ = 0;
        other.sentinel_.next = other.sentinel_.previous = &other.sentinel_;
    }

    void clear() noexcept {
        while (!empty()) erase(begin());
    }

private:
    Link sentinel_;
    std::size_t size_ = 0;
};
