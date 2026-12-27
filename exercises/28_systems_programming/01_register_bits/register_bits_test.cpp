#include "register_bits.hpp"

#include <doctest/doctest.h>

#include <cstdint>

namespace {
// Behaves like a hardware register and counts how often it is touched.
struct FakeRegister {
    std::uint32_t value = 0;
    mutable int reads = 0;
    int writes = 0;

    operator std::uint32_t() const {
        ++reads;
        return value;
    }
    FakeRegister& operator=(std::uint32_t v) {
        ++writes;
        value = v;
        return *this;
    }
};

// A status register: writing a 1 clears that flag.
struct WriteOneToClear {
    std::uint32_t value = 0;
    operator std::uint32_t() const { return value; }
    WriteOneToClear& operator=(std::uint32_t v) {
        value &= ~v;
        return *this;
    }
};
}  // namespace

TEST_CASE("a mask has a 1 for every bit of its field") {
    CHECK(mask(uart::enable) == 0x1u);
    CHECK(mask(uart::parity) == 0x6u);
    CHECK(mask(uart::data_bits) == 0x78u);
    CHECK(mask(uart::divisor) == 0xFFFF0000u);
}

TEST_CASE("a field may fill the whole register") {
    CHECK(mask(Field{0, 32}) == 0xFFFFFFFFu);
    CHECK(mask(Field{31, 1}) == 0x80000000u);
}

TEST_CASE("reading moves the field down to bit 0") {
    const std::uint32_t reg = (208u << 16) | (8u << 3) | (2u << 1) | 1u;
    CHECK(read_field(reg, uart::enable) == 1);
    CHECK(read_field(reg, uart::parity) == 2);
    CHECK(read_field(reg, uart::data_bits) == 8);
    CHECK(read_field(reg, uart::divisor) == 208);
}

TEST_CASE("writing a field leaves all other bits alone") {
    std::uint32_t reg = 0xFFFFFFFF;
    write_field(reg, uart::parity, 1);
    CHECK_MESSAGE(reg == 0xFFFFFFFBu, "only bits 1 and 2 may change: old bits of the field go, the others stay");
    write_field(reg, uart::divisor, 0);
    CHECK(reg == 0x0000FFFBu);
}

TEST_CASE("a value that is too big does not spill into the neighbours") {
    std::uint32_t reg = 0;
    write_field(reg, uart::parity, 0xFF);
    CHECK(reg == 0x6u);
}

TEST_CASE("a volatile register works too") {
    volatile std::uint32_t reg = 0;
    write_field(reg, uart::data_bits, 9);
    CHECK(read_field(reg, uart::data_bits) == 9);
}

TEST_CASE("the hardware sees one read and one write") {
    FakeRegister reg;
    write_field(reg, uart::divisor, 26);
    CHECK(reg.value == 26u << 16);
    CHECK_MESSAGE(reg.reads == 1, "read the register once, into a local variable");
    CHECK_MESSAGE(reg.writes == 1, "write once, so the device never sees a half-finished value");
}

TEST_CASE("clearing one flag keeps the events nobody has handled yet") {
    WriteOneToClear status{0b1011};
    clear_flags(status, 0b0001);
    CHECK_MESSAGE(status.value == 0b1010u, "only flag 0 should be cleared, the flags 1 and 3 are still waiting");
}
