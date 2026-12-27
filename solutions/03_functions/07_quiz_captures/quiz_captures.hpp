// quiz_captures: solution

#pragma once

// 1. The copy was made when x was still 1. Later changes don't reach it.
inline constexpr int answer1{1};

// 2. By reference, the lambda reads the original x when it is called.
inline constexpr int answer2{5};

// 3. The lambda changes the original: 10 + 1 + 2.
inline constexpr int answer3{13};

// 4. The lambda has only changed its own copy. The x outside is still 10.
inline constexpr int answer4{10};

// 5. The copy lives as long as the lambda does: 11 after the first call, then 13.
inline constexpr int answer5{13};

// 6. When it was copied, count had reached 2. From then on the two are separate, so the
// third call of count changes nothing for `other`, which now goes from 2 to 3.
inline constexpr int answer6{3};

// 7. a is the copied 1, b the current 7.
inline constexpr int answer7{17};

// A rule of thumb from practice: capture by reference if the lambda is used right away,
// for example in std::ranges::sort. Capture by copy if it is stored and called later,
// because by then the original variable may not exist any more.
