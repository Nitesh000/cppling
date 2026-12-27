// container_quiz: solution

#pragma once

// 1: `b = a` copied all elements. Changing the copy leaves a alone.
inline constexpr int answer1 = 1;

// 2: b is only a second name for a, so there is one list.
inline constexpr int answer2 = 99;

// 3: `int n` is a copy of each element, and only the copy became 10. To change
// the elements, write `for (int& n : a)`. The sum is still 1 + 2 + 3.
inline constexpr int answer3 = 6;

// 4: four elements, all with the value 2.
inline constexpr int answer4 = 4;

// 5: two elements, 4 and 2. This difference surprises even professionals. Many
// use round brackets only for "how many" and curly ones for everything else.
inline constexpr int answer5 = 2;

// 6: vector(3) already has three zeros, and push_back adds a fourth element.
// A common bug: people give a size and then push_back all the values.
inline constexpr int answer6 = 4;

// 7: the 7 was destroyed by the first resize. The new element starts as 0.
inline constexpr int answer7 = 0;

// 8: reserve only asks for memory in advance, so that later push_backs don't
// have to. The size counts real elements. capacity() would be at least 100.
inline constexpr int answer8 = 1;
