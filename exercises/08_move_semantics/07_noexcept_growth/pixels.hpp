// Picture data that counts its copies. Don't change it.

#pragma once

#include <cstddef>
#include <utility>
#include <vector>

class Pixels {
public:
    explicit Pixels(std::size_t size) : data_(size) {}
    Pixels(const Pixels& o) : data_(o.data_) { ++copies; }
    Pixels(Pixels&& o) noexcept : data_(std::move(o.data_)) {}
    Pixels& operator=(const Pixels& o) {
        data_ = o.data_;
        ++copies;
        return *this;
    }
    Pixels& operator=(Pixels&& o) noexcept {
        data_ = std::move(o.data_);
        return *this;
    }

    std::size_t size() const { return data_.size(); }

    static inline int copies = 0;

private:
    std::vector<unsigned char> data_;
};
