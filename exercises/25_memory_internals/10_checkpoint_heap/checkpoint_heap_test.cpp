#include "checkpoint_heap.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <map>
#include <memory_resource>
#include <new>
#include <random>
#include <set>
#include <span>
#include <string>
#include <vector>

namespace {
struct Memory {
    explicit Memory(std::size_t n) : bytes(n) {}
    std::vector<std::byte> bytes;
    operator std::span<std::byte>() { return bytes; }
    bool contains(const void* p, std::size_t size) const {
        auto* b = static_cast<const std::byte*>(p);
        return b >= bytes.data() && b + size <= bytes.data() + bytes.size();
    }
};
bool aligned(const void* p) { return reinterpret_cast<std::uintptr_t>(p) % 16 == 0; }
void fill(void* p, std::size_t size, int value) { std::fill_n(static_cast<std::byte*>(p), size, std::byte(value)); }
bool holds(const void* p, std::size_t size, int value) {
    return std::all_of(static_cast<const std::byte*>(p), static_cast<const std::byte*>(p) + size, [=](std::byte b) { return b == std::byte(value); });
}
}  // namespace

TEST_CASE("1: a new heap is one large free block") {
    Memory memory(4096);
    Heap heap(memory);
    auto s = heap.stats();
    CHECK(s.used_blocks == 0);
    CHECK(s.free_blocks == 1);
    CHECK_MESSAGE(s.free_bytes > 4096 - 100, "only a header should be missing");
    CHECK(s.free_bytes < 4096);
    CHECK(s.largest_free == s.free_bytes);
}

TEST_CASE("1: awkward pieces of memory") {
    Memory memory(1024);
    for (std::size_t shift = 0; shift < 17; ++shift) {
        CAPTURE(shift);
        Heap heap(std::span(memory.bytes).subspan(shift, 500 + shift));
        void* p = heap.allocate(100);
        REQUIRE(p != nullptr);
        CHECK(aligned(p));
        fill(p, 100, 1);
        heap.deallocate(p);
    }
    for (std::size_t size : {0, 1, 15, 16, 31, 32}) {
        CAPTURE(size);
        Heap tiny(std::span(memory.bytes).subspan(1, size));
        CHECK(tiny.allocate(1) == nullptr);
        CHECK(tiny.stats().used_blocks == 0);
        CHECK(tiny.stats().largest_free == 0);
    }
}

TEST_CASE("2: allocations are aligned, inside the memory and separate") {
    Memory memory(4096);
    Heap heap(memory);
    std::vector<void*> all;
    for (int i = 0; i < 10; ++i) {
        void* p = heap.allocate(std::size_t(i) * 7);
        REQUIRE(p != nullptr);
        CHECK(aligned(p));
        CHECK(memory.contains(p, std::size_t(i) * 7));
        fill(p, std::size_t(i) * 7, i);
        all.push_back(p);
    }
    CHECK_MESSAGE(std::set<void*>(all.begin(), all.end()).size() == 10, "each allocation needs an address of its own, even with size 0");
    for (int i = 0; i < 10; ++i) CHECK_MESSAGE(holds(all[std::size_t(i)], std::size_t(i) * 7, i), "allocation " << i << " was overwritten by another one");
    CHECK(heap.stats().used_blocks == 10);
}

TEST_CASE("2: only what was asked for is taken from a large block") {
    Memory memory(4096);
    Heap heap(memory);
    const auto before = heap.stats().free_bytes;
    REQUIRE(heap.allocate(20) != nullptr);
    auto s = heap.stats();
    CHECK_MESSAGE(s.used_bytes == 32, "20 is rounded up to the next multiple of 16");
    CHECK(s.free_blocks == 1);
    CHECK(s.free_bytes < before - 32);
    CHECK(s.free_bytes >= before - 32 - 48);
}

TEST_CASE("2: a request that doesn't fit returns nullptr and changes nothing") {
    Memory memory(1024);
    Heap heap(memory);
    const auto largest = heap.stats().largest_free;
    CHECK(heap.allocate(largest + 1) == nullptr);
    CHECK(heap.allocate(std::numeric_limits<std::size_t>::max()) == nullptr);
    CHECK(heap.allocate(std::numeric_limits<std::size_t>::max() - 40) == nullptr);
    CHECK(heap.stats().free_blocks == 1);
    void* p = heap.allocate(largest);
    REQUIRE_MESSAGE(p != nullptr, "the whole block fits exactly");
    CHECK(heap.stats().free_blocks == 0);
    CHECK(heap.allocate(1) == nullptr);
    heap.deallocate(p);
    CHECK(heap.stats().largest_free == largest);
}

TEST_CASE("3: a freed block is used again") {
    Memory memory(4096);
    Heap heap(memory);
    void* a = heap.allocate(64);
    void* b = heap.allocate(64);
    REQUIRE(a != nullptr);
    REQUIRE(b != nullptr);
    heap.deallocate(a);
    CHECK_MESSAGE(heap.allocate(64) == a, "first fit: the first block is free and large enough");
    heap.deallocate(nullptr);
    CHECK(heap.stats().used_blocks == 2);
}

TEST_CASE("3: free neighbours are merged, in every order") {
    std::vector<int> order{0, 1, 2};
    do {
        CAPTURE(order[0]);
        CAPTURE(order[1]);
        CAPTURE(order[2]);
        Memory memory(1024);
        Heap heap(memory);
        const auto fresh = heap.stats();
        void* p[3] = {heap.allocate(100), heap.allocate(200), heap.allocate(50)};
        for (int i : order) {
            REQUIRE(p[i] != nullptr);
            heap.deallocate(p[i]);
        }
        const auto s = heap.stats();
        CHECK(s.used_blocks == 0);
        CHECK(s.free_blocks == 1);
        CHECK(s.free_bytes == fresh.free_bytes);
    } while (std::next_permutation(order.begin(), order.end()));
}

TEST_CASE("3: blocks that are still in use are never merged") {
    Memory memory(1024);
    Heap heap(memory);
    void* a = heap.allocate(48);
    void* b = heap.allocate(48);
    void* c = heap.allocate(48);
    void* wall = heap.allocate(48);
    REQUIRE(wall != nullptr);
    fill(b, 48, 7);
    heap.deallocate(a);
    heap.deallocate(c);
    CHECK(heap.stats().free_blocks == 3);
    CHECK(holds(b, 48, 7));
    heap.deallocate(b);
    CHECK_MESSAGE(heap.stats().free_blocks == 2, "b was the last wall between a and c");
    CHECK_MESSAGE(heap.allocate(150) == a, "a, b and c together have room for 150 bytes");
}

TEST_CASE("4: a long random life") {
    Memory memory(32 * 1024);
    Heap heap(memory);
    const auto fresh = heap.stats();
    struct Item {
        void* p;
        std::size_t size;
        int value;
    };
    std::vector<Item> items;
    std::mt19937 random(2024);
    int refused = 0;
    for (int step = 0; step < 6000; ++step) {
        if (items.empty() || random() % 100 < 55) {
            const std::size_t size = random() % 700;
            void* p = heap.allocate(size);
            if (!p) {
                ++refused;
                REQUIRE_MESSAGE(heap.stats().largest_free < size, "a free block was large enough, but allocate returned nullptr");
                continue;
            }
            REQUIRE(aligned(p));
            REQUIRE(memory.contains(p, size));
            fill(p, size, step % 251);
            items.push_back({p, size, step % 251});
        } else {
            std::swap(items[random() % items.size()], items.back());
            const Item i = items.back();
            items.pop_back();
            REQUIRE_MESSAGE(holds(i.p, i.size, i.value), "somebody else wrote into a used block");
            heap.deallocate(i.p);
        }
        if (step % 50 == 0) {
            const auto s = heap.stats();
            REQUIRE(s.used_blocks == items.size());
            REQUIRE_MESSAGE(s.free_blocks <= s.used_blocks + 1, "there are free blocks next to each other");
        }
    }
    CHECK_MESSAGE(refused > 0, "this much doesn't fit into 32 KB");
    for (auto& i : items) heap.deallocate(i.p);
    CHECK(heap.stats().free_blocks == 1);
    CHECK(heap.stats().free_bytes == fresh.free_bytes);
}

TEST_CASE("5: standard containers live in your heap") {
    Memory memory(64 * 1024);
    Heap heap(memory);
    HeapResource resource(heap);
    {
        std::pmr::map<std::pmr::string, int> ages(&resource);
        for (int i = 0; i < 100; ++i) ages.emplace("a person with a rather long name " + std::to_string(i), i);
        CHECK(ages.size() == 100);
        CHECK(ages.at("a person with a rather long name 42") == 42);
        CHECK_MESSAGE(heap.stats().used_blocks >= 200, "one block per node and one per name");
        CHECK(memory.contains(&*ages.begin(), 1));
    }
    CHECK(heap.stats().used_blocks == 0);
}

TEST_CASE("5: a full heap and exotic alignments throw") {
    Memory memory(1024);
    Heap heap(memory);
    HeapResource resource(heap);
    std::pmr::vector<int> v(&resource);
    CHECK_THROWS_AS(v.resize(1000), std::bad_alloc);
    void* p = nullptr;
    CHECK_THROWS_AS(p = resource.allocate(8, 64), std::bad_alloc);
    if (p) resource.deallocate(p, 8, 64);
    CHECK(heap.stats().used_blocks == 0);
}
