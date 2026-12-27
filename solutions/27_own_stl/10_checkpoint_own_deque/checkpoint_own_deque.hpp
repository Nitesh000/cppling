// checkpoint_own_deque: solution

#pragma once

#include <algorithm>
#include <compare>
#include <cstddef>
#include <initializer_list>
#include <iterator>
#include <memory>
#include <type_traits>
#include <utility>

template <class T>
class Deque {
    static_assert(std::is_nothrow_move_constructible_v<T>);

public:
    template <bool Const>
    class Iterator {
    public:
        using value_type = T;
        using difference_type = std::ptrdiff_t;
        using reference = std::conditional_t<Const, const T&, T&>;
        using pointer = std::conditional_t<Const, const T*, T*>;
        using iterator_category = std::random_access_iterator_tag;

        Iterator() = default;
        // From iterator to const_iterator, but not back. It is a template, because a plain Iterator(const Iterator<false>&)
        // would replace the ordinary copy constructor of Iterator<false>.
        template <bool Other>
            requires(Const && !Other)
        Iterator(const Iterator<Other>& other)
            : deque_(other.deque_), index_(other.index_) {}

        reference operator*() const { return (*deque_)[index_]; }
        pointer operator->() const { return &**this; }
        reference operator[](difference_type n) const { return *(*this + n); }

        // += does the work, and all the others are built on it. The conversion makes a negative n wrap around, and the
        // addition wraps back: this is well defined for unsigned numbers.
        Iterator& operator+=(difference_type n) {
            index_ += static_cast<std::size_t>(n);
            return *this;
        }
        Iterator& operator-=(difference_type n) { return *this += -n; }
        Iterator& operator++() { return *this += 1; }
        Iterator& operator--() { return *this += -1; }
        Iterator operator++(int) {
            auto old = *this;
            ++*this;
            return old;
        }
        Iterator operator--(int) {
            auto old = *this;
            --*this;
            return old;
        }

        // Friends, not members: both sides are treated alike, so an iterator can be compared with a const_iterator.
        friend Iterator operator+(Iterator it, difference_type n) { return it += n; }
        friend Iterator operator+(difference_type n, Iterator it) { return it += n; }
        friend Iterator operator-(Iterator it, difference_type n) { return it -= n; }
        friend difference_type operator-(const Iterator& a, const Iterator& b) {
            return static_cast<difference_type>(a.index_) - static_cast<difference_type>(b.index_);
        }
        friend bool operator==(const Iterator& a, const Iterator& b) { return a.index_ == b.index_; }
        friend std::strong_ordering operator<=>(const Iterator& a, const Iterator& b) { return a.index_ <=> b.index_; }

    private:
        friend class Deque;
        friend class Iterator<true>;
        using Owner = std::conditional_t<Const, const Deque, Deque>;
        Iterator(Owner* deque, std::size_t index) : deque_(deque), index_(index) {}

        Owner* deque_ = nullptr;
        std::size_t index_ = 0;
    };
    using iterator = Iterator<false>;
    using const_iterator = Iterator<true>;
    using value_type = T;
    using reference = T&;
    using const_reference = const T&;
    using size_type = std::size_t;

    Deque() = default;
    // Both constructors delegate to Deque(). If a copy throws, the destructor runs and frees what was built so far.
    Deque(std::initializer_list<T> values) : Deque() {
        for (const T& v : values) push_back(v);
    }
    Deque(const Deque& other) : Deque() {
        for (std::size_t i = 0; i < other.size_; ++i) push_back(other[i]);
    }
    Deque(Deque&& other) noexcept { swap(other); }
    Deque& operator=(const Deque& other) {
        Deque copy(other);
        swap(copy);
        return *this;
    }
    Deque& operator=(Deque&& other) noexcept {
        Deque taken(std::move(other));
        swap(taken);
        return *this;
    }
    ~Deque() {
        clear();
        if (slots_) std::allocator<T>{}.deallocate(slots_, capacity_);
    }

    template <class... Args>
    T& emplace_back(Args&&... args) {
        if (size_ == capacity_) return grow(size_, 0, std::forward<Args>(args)...);
        T* place = std::construct_at(slots_ + slot(size_), std::forward<Args>(args)...);
        ++size_;
        return *place;
    }
    template <class... Args>
    T& emplace_front(Args&&... args) {
        if (size_ == capacity_) return grow(0, 1, std::forward<Args>(args)...);
        const std::size_t before = (first_ == 0 ? capacity_ : first_) - 1;
        T* place = std::construct_at(slots_ + before, std::forward<Args>(args)...);
        first_ = before;
        ++size_;
        return *place;
    }
    void push_back(const T& value) { emplace_back(value); }
    void push_back(T&& value) { emplace_back(std::move(value)); }
    void push_front(const T& value) { emplace_front(value); }
    void push_front(T&& value) { emplace_front(std::move(value)); }

    void pop_back() {
        --size_;
        std::destroy_at(slots_ + slot(size_));
    }
    void pop_front() {
        std::destroy_at(slots_ + first_);
        first_ = slot(1);
        --size_;
    }
    void clear() {
        while (!empty()) pop_back();
    }

    void swap(Deque& other) noexcept {
        std::swap(slots_, other.slots_);
        std::swap(capacity_, other.capacity_);
        std::swap(first_, other.first_);
        std::swap(size_, other.size_);
    }

    T& operator[](std::size_t i) { return slots_[slot(i)]; }
    const T& operator[](std::size_t i) const { return slots_[slot(i)]; }
    T& front() { return (*this)[0]; }
    T& back() { return (*this)[size_ - 1]; }

    std::size_t size() const { return size_; }
    std::size_t capacity() const { return capacity_; }
    bool empty() const { return size_ == 0; }

    iterator begin() { return {this, 0}; }
    iterator end() { return {this, size_}; }
    const_iterator begin() const { return {this, 0}; }
    const_iterator end() const { return {this, size_}; }

    friend bool operator==(const Deque& a, const Deque& b) { return std::ranges::equal(a, b); }  // the iterators pay off

private:
    // Cheaper than %: the sum can pass the end only once. With capacities that are powers of two, & would do as well.
    std::size_t slot(std::size_t i) const {
        const std::size_t s = first_ + i;
        return s >= capacity_ ? s - capacity_ : s;
    }

    // Gets a larger block, creates the new element at position `extra` and moves the others behind `offset`. The new element
    // comes first: its arguments may refer to an old element, and if it throws, nothing has been moved yet.
    template <class... Args>
    T& grow(std::size_t extra, std::size_t offset, Args&&... args) {
        const std::size_t capacity = std::max<std::size_t>(8, capacity_ * 2);
        T* block = std::allocator<T>{}.allocate(capacity);
        try {
            std::construct_at(block + extra, std::forward<Args>(args)...);
        } catch (...) {
            std::allocator<T>{}.deallocate(block, capacity);
            throw;
        }
        for (std::size_t i = 0; i < size_; ++i) {
            T& old = (*this)[i];
            std::construct_at(block + offset + i, std::move(old));
            std::destroy_at(&old);
        }
        if (slots_) std::allocator<T>{}.deallocate(slots_, capacity_);
        slots_ = block;
        capacity_ = capacity;
        first_ = 0;
        ++size_;
        return block[extra];
    }

    // std::deque is built differently: a list of small blocks. It never moves its elements when it grows, so references to
    // them stay valid, but each access needs two steps. A ring buffer is faster in most programs.
    T* slots_ = nullptr;
    std::size_t capacity_ = 0;
    std::size_t first_ = 0;
    std::size_t size_ = 0;
};

static_assert(std::random_access_iterator<Deque<int>::iterator>);
static_assert(std::random_access_iterator<Deque<int>::const_iterator>);
