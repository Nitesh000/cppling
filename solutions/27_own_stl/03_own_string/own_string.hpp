// own_string: solution

#pragma once

#include <algorithm>
#include <cstddef>
#include <cstring>
#include <string_view>
#include <utility>

class String {
public:
    String() noexcept { small_[0] = '\0'; }
    String(const char* text) : String(std::string_view(text)) {}
    explicit String(std::string_view text) : size_(text.size()) {
        if (size_ > short_max) {
            data_ = new char[size_ + 1];
            capacity_ = size_;  // makes capacity_ the active member of the union
        }
        std::copy_n(text.data(), size_, data_);
        data_[size_] = '\0';
    }

    String(const String& other) : String(other.view()) {}
    String(String&& other) noexcept { take(other); }
    // `other` is a separate object: copied or moved by the caller. So self-assignment needs no special case.
    String& operator=(String other) noexcept {
        if (!is_short()) delete[] data_;
        take(other);
        return *this;
    }
    ~String() {
        if (!is_short()) delete[] data_;
    }

    void append(std::string_view text) {
        const std::size_t size = size_ + text.size();
        if (size <= capacity()) {
            std::memmove(data_ + size_, text.data(), text.size());
        } else {
            const std::size_t capacity = std::max(size, this->capacity() * 2);
            char* bigger = new char[capacity + 1];
            std::copy_n(data_, size_, bigger);
            std::copy_n(text.data(), text.size(), bigger + size_);
            // The order matters. text may point into small_, and writing capacity_ destroys small_, because they share their
            // bytes. So copy first, then change the union.
            if (!is_short()) delete[] data_;
            data_ = bigger;
            capacity_ = capacity;
        }
        size_ = size;
        data_[size_] = '\0';
    }

    std::size_t size() const { return size_; }
    std::size_t capacity() const { return is_short() ? short_max : capacity_; }
    const char* c_str() const { return data_; }
    std::string_view view() const { return {data_, size_}; }
    char& operator[](std::size_t i) { return data_[i]; }

    friend bool operator==(const String& a, const String& b) { return a.view() == b.view(); }

private:
    static constexpr std::size_t short_max = 15;

    bool is_short() const { return data_ == small_; }

    // Expects that this string owns no block.
    void take(String& other) noexcept {
        if (other.is_short()) {
            data_ = small_;
            std::copy_n(other.small_, sizeof small_, small_);  // always 16 bytes: a single instruction, no loop
        } else {
            data_ = other.data_;
            capacity_ = other.capacity_;
        }
        size_ = other.size_;
        other.data_ = other.small_;
        other.size_ = 0;
        other.small_[0] = '\0';
    }

    // This is the layout of GCC's std::string. Reading needs no `if`, since data_ always points to the text, but the
    // object can't be moved with a plain memcpy. libc++ (Clang, macOS) has no such self-pointer: it hides a flag in one
    // byte, fits 22 characters into 24 bytes, and pays with a branch for every access.
    char* data_ = small_;
    std::size_t size_ = 0;
    union {
        std::size_t capacity_;
        char small_[short_max + 1];
    };
};
