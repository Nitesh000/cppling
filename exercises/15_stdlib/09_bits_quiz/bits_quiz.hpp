// bits_quiz: Quiz: Bits and pieces
//
// Every whole number is stored as bits. The bit on the right is worth 1, the next 2,
// then 4, 8, 16 ... So 13 is 8 + 4 + 1:
//
//     0 0 0 0 1 1 0 1
//     128 ...  8 4 2 1          written in C++: 0b0000'1101
//
// Programs use single bits as switches, in file formats, in hardware and in fast data
// structures. The header <bit> has names for the usual questions, and most of them are a
// single instruction for the processor:
//
//     std::popcount(x)        how many bits are 1?
//     std::countr_zero(x)     how many zeros on the right, before the first 1?
//     std::countl_zero(x)     how many zeros on the left? Depends on the size of the type!
//     std::bit_width(x)       how many bits are needed to write x?
//     std::bit_ceil(x)        the next power of two (or x itself, if it is one)
//     std::rotl(x, n)         moves to the left; what falls out comes back on the right
//
// They want *unsigned* types.
//
// YOUR TASK: here x is 44, that is 0b0010'1100. Work out the answers with paper and pencil,
// and replace the -1. The tests run the real code and compare.
//
// Check it:  ./cppling check bits_quiz
// Stuck?     ./cppling hint bits_quiz

#pragma once

// 1.  std::popcount(44u)
inline constexpr int answer1 = -1;

// 2.  std::countr_zero(44u)
inline constexpr int answer2 = -1;

// 3.  std::countl_zero(std::uint32_t{44})
inline constexpr int answer3 = -1;

// 4.  std::bit_width(44u)
inline constexpr int answer4 = -1;

// 5.  std::bit_ceil(44u)
inline constexpr int answer5 = -1;

// 6.  44u & (44u - 1)       (a famous trick. What did it do to the bits?)
inline constexpr int answer6 = -1;

// 7.  std::rotl(std::uint8_t{0b1000'0001}, 1)       (as a normal number)
inline constexpr int answer7 = -1;

// 8.  std::uint8_t one = 1;
//     int result = ~one;       (~ turns every bit around. But bits of which type?)
inline constexpr int answer8 = -1;
