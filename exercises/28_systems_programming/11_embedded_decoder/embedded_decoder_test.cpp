#include "embedded_decoder.hpp"

#include <doctest/doctest.h>

#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <initializer_list>
#include <new>
#include <span>
#include <type_traits>
#include <utility>
#include <vector>

namespace {
int allocations = 0;

using Bytes = std::vector<int>;

template <std::size_t N>
std::vector<Bytes> decode(FrameDecoder<N>& decoder, const Bytes& wire) {
    std::vector<Bytes> frames;
    for (int b : wire) {
        if (decoder.feed(static_cast<std::uint8_t>(b))) {
            const std::span<const std::uint8_t> p = decoder.payload();
            frames.emplace_back(p.begin(), p.end());
        }
    }
    return frames;
}
}  // namespace

void* operator new(std::size_t n) {
    ++allocations;
    if (void* p = std::malloc(n ? n : 1)) return p;
    throw std::bad_alloc();
}
void operator delete(void* p) noexcept { std::free(p); }
void operator delete(void* p, std::size_t) noexcept { std::free(p); }

TEST_CASE("a good frame is decoded") {
    FrameDecoder<8> d;
    CHECK(decode(d, {0x7E, 3, 0x10, 0x20, 0x30, 0x60}) == std::vector<Bytes>{{0x10, 0x20, 0x30}});
    CHECK(d.errors() == 0);
}

TEST_CASE("noise between frames is skipped") {
    FrameDecoder<8> d;
    CHECK(decode(d, {1, 2, 0x7E, 1, 5, 5, 99, 0x7E, 2, 1, 2, 3}) == std::vector<Bytes>{{5}, {1, 2}});
    CHECK(d.errors() == 0);
}

TEST_CASE("the checksum keeps only 8 bits") {
    FrameDecoder<8> d;
    CHECK(decode(d, {0x7E, 2, 0xFF, 0x03, 0x02}) == std::vector<Bytes>{{0xFF, 0x03}});
}

TEST_CASE("a start byte inside the payload is data") {
    FrameDecoder<8> d;
    CHECK(decode(d, {0x7E, 2, 0x7E, 0x01, 0x7F}) == std::vector<Bytes>{{0x7E, 0x01}});
}

TEST_CASE("a damaged frame is counted, and the next one works") {
    FrameDecoder<8> d;
    CHECK(decode(d, {0x7E, 2, 1, 2, 77, 0x7E, 1, 9, 9}) == std::vector<Bytes>{{9}});
    CHECK(d.errors() == 1);
}

TEST_CASE("a length that doesn't fit is an error, not an overflow") {
    FrameDecoder<4> d;
    CHECK(decode(d, {0x7E, 5, 0x7E, 0, 0x7E, 4, 1, 1, 1, 1, 4}) == std::vector<Bytes>{{1, 1, 1, 1}});
    CHECK(d.errors() == 2);
}

TEST_CASE("the biggest payload fits") {
    FrameDecoder<255> d;
    Bytes wire{0x7E, 255};
    wire.insert(wire.end(), 255, 1);
    wire.push_back(255);
    CHECK(decode(d, wire) == std::vector<Bytes>{Bytes(255, 1)});
}

TEST_CASE("decoding never allocates memory") {
    const int before = allocations;
    {
        FrameDecoder<64> d;
        for (int round = 0; round < 10; ++round) {
            d.feed(0x7E);
            d.feed(40);
            for (int i = 0; i < 40; ++i) d.feed(1);
            d.feed(40);
        }
    }
    const int used = allocations - before;
    CHECK_MESSAGE(used == 0, "the decoder allocated memory ", used, " times");
}

TEST_CASE("the decoder fits on a small chip") {
    using D = FrameDecoder<64>;
    CHECK_MESSAGE(sizeof(D) <= 64 + 16, "sizeof(FrameDecoder<64>) is ", sizeof(D));
    CHECK(std::is_trivially_destructible_v<D>);
    CHECK(std::is_trivially_copyable_v<D>);
    CHECK(noexcept(std::declval<D&>().feed(std::uint8_t{0})));
    CHECK(noexcept(std::declval<const D&>().payload()));
    CHECK(noexcept(std::declval<const D&>().errors()));
}
