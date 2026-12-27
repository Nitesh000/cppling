// sql_quiz: solution
#pragma once

// 1. None. A comparison with NULL gives NULL, never true. Write `age IS NULL`.
inline constexpr int question1 = 0;

// 2. Only Mia. For Tom the answer is "unknown", so Tom is missing in "= 3" *and* in "<> 3". Many
// wrong reports come from this. NOT NULL in the table definition prevents it.
inline constexpr int question2 = 1;

// 3. count(column) counts the values that aren't NULL.
inline constexpr int question3 = 2;

// 4. Rex appears twice, once per visit. Tom has no visit and disappears.
inline constexpr int question4 = 3;

// 5. The same three, plus Tom, with NULL in the columns of the visit.
inline constexpr int question5 = 4;

// 6. Whole numbers stay whole numbers, as in C++. Write 7 / 2.0 for 3.5. (MySQL differs here!)
inline constexpr int question6 = 3;

// 7. Two groups, dog with 1 and cat with 2. WHERE filters rows before grouping, HAVING filters
// groups afterwards.
inline constexpr int question7 = 1;
