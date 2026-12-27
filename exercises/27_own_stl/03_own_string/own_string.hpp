// own_string: A string that hides short texts
//
// Most strings are short: names, words, keys. All standard libraries therefore store short texts inside the string
// object itself. This is the SHORT STRING OPTIMISATION (SSO). The trick is that a string on the heap needs a capacity, and
// a short one doesn't: its capacity is always 15. So the same bytes can serve two purposes, with a union:
//
//     long:   data_ ---> heap     size_ 40    | capacity_ 64 ....... |
//     short:  data_ --+           size_ 5     | h  e  l  l  o  \0 .. |    <- small_, 16 bytes
//                     +-----------------------^
//
//     union { std::size_t capacity_; char small_[16]; };      // an anonymous union: only one of them is in use
//
// How does the string know which one is in use? data_ tells: it points either to small_ or somewhere else.
//
// YOUR TASK: the class String below works, but it goes to the heap for every text, even an empty one. Add the short
// string optimisation:
//   - Texts of up to 15 characters live inside the object. sizeof(String) must not exceed 32.
//   - Moving a long string takes over the heap block. A moved-from string is empty and usable.
//   - Everything else stays as it is: c_str() ends with '\0', capacity() is the number of characters that fit without a
//     new block, and the capacity at least doubles when append needs more. s.append(s.view()) works.
//
// Check it:  ./cppling check own_string
// Stuck?     ./cppling hint own_string

#pragma once

#include <algorithm>
#include <cstddef>
#include <cstring>
#include <string_view>
#include <utility>

class String {
public:
    String() : String(std::string_view{}) {}
    String(const char* text) : String(std::string_view(text)) {}
    explicit String(std::string_view text) : data_(new char[text.size() + 1]), size_(text.size()), capacity_(text.size()) {
        std::copy_n(text.data(), size_, data_);
        data_[size_] = '\0';
    }

    String(const String& other) : String(other.view()) {}
    String(String&& other) : String() { swap(other); }
    String& operator=(String other) {
        swap(other);
        return *this;
    }
    ~String() { delete[] data_; }

    void append(std::string_view text) {
        const std::size_t size = size_ + text.size();
        if (size <= capacity_) {
            std::memmove(data_ + size_, text.data(), text.size());
        } else {
            const std::size_t capacity = std::max(size, capacity_ * 2);
            char* bigger = new char[capacity + 1];
            std::copy_n(data_, size_, bigger);
            std::copy_n(text.data(), text.size(), bigger + size_);
            delete[] data_;  // only now: text may be a part of this string
            data_ = bigger;
            capacity_ = capacity;
        }
        size_ = size;
        data_[size_] = '\0';
    }

    void swap(String& other) {
        std::swap(data_, other.data_);
        std::swap(size_, other.size_);
        std::swap(capacity_, other.capacity_);
    }

    std::size_t size() const { return size_; }
    std::size_t capacity() const { return capacity_; }
    const char* c_str() const { return data_; }
    std::string_view view() const { return {data_, size_}; }
    char& operator[](std::size_t i) { return data_[i]; }

    friend bool operator==(const String& a, const String& b) { return a.view() == b.view(); }

private:
    char* data_;
    std::size_t size_;
    std::size_t capacity_;
};
