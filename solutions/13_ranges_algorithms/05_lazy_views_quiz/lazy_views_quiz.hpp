// lazy_views_quiz: solution

#pragma once

// 1. Building a view only stores a reference to v and the function.
inline constexpr int answer1 = 0;

// 2. A view has no memory, so the second loop calculates everything again. If the
//    function is expensive and you need the values twice, copy them into a vector.
inline constexpr int answer2 = 20;

// 3. The view looks at v itself, and only when it is read. So it sees the 7, and
//    returns its square. Handy, but it also means: v must outlive the view.
inline constexpr int answer3 = 49;

// 4. The filter reads all 10 squares to test them. Your loop then reads the 5 that
//    passed, and each read calls `square` again: 10 + 5.
inline constexpr int answer4 = 15;

// 5. Filtering first means only the 5 even numbers are ever squared. As a rule:
//    filter early, transform late.
inline constexpr int answer5 = 5;

// 6. begin() tests 1, 2. The first ++ tests 3, 4. After using the 4 the loop does
//    ++ once more before it compares with the end, and that tests 5, 6. This one
//    surprises experts too. It hurts when the next match is far away, or when the
//    range is endless and has no next match: then the loop never ends.
inline constexpr int answer6 = 6;

// 7. take(3) gives 1 2 3, and reversed that starts with 3. The other order
//    (reverse, then take) would start with 10.
inline constexpr int answer7 = 3;
