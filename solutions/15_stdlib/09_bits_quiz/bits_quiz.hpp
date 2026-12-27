// bits_quiz: solution

#pragma once

// 44 = 32 + 8 + 4 = 0b0010'1100

// 1. Three bits are set: 32, 8 and 4. (<bit> has a typical use for this: counting how
//    many switches are on.)
inline constexpr int answer1 = 3;

// 2. Two zeros on the right. It also says: 44 can be divided by 2 twice.
inline constexpr int answer2 = 2;

// 3. 32 bits, 6 of them needed, so 26 zeros. For a std::uint8_t it would be 2.
inline constexpr int answer3 = 26;

// 4. 101100 has six digits.
inline constexpr int answer4 = 6;

// 5. 32 is too small, the next is 64. Hash tables and ring buffers choose their size so.
inline constexpr int answer5 = 64;

// 6. 44 is 101100 and 43 is 101011. The & keeps 101000 = 40: the lowest 1 has gone. If
//    the result is 0, x had only one bit and was a power of two. Today we write
//    std::has_single_bit(x), which says the same in words.
inline constexpr int answer6 = 40;

// 7. 1000'0001 becomes 0000'0011. A shift with << would have lost the bit on the left.
//    Rotations are the heart of many hash and encryption functions.
inline constexpr int answer7 = 3;

// 8. Before the ~, the uint8_t is turned into an int with 32 bits. All 31 zeros in front
//    become ones too, and that int is -2, not 254. If you want 8 bits, convert the
//    result back: static_cast<std::uint8_t>(~one).
inline constexpr int answer8 = -2;
