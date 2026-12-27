// reference_quiz: Quiz: pointer or reference?
//
// Both lead to another variable, but there are differences:
//
//                                 reference int& r    pointer int* p
//     must lead to something      yes                 no, can be nullptr
//     can change its target       never               yes, p = &other
//     to reach the value          r                   *p
//
// So `r = b` never makes r a name for b. It writes the value of b into the
// variable that r stands for. For pointers, look closely where the star is:
// `p = ...` changes the pointer, `*p = ...` changes the value it leads to.
//
// A tip from professionals: draw boxes and arrows on paper.
//
// YOUR TASK: work out each answer in your head, and replace the -1 with it.
// Change only the numbers.
//
// Check it:  ./cppling check reference_quiz
// Stuck?     ./cppling hint reference_quiz

#pragma once

// Question 1: what is a at the end?
//     int a = 1, b = 2;
//     int* p = &a;
//     p = &b;
//     *p = 9;
inline constexpr int answer1 = -1;

// Question 2: what is a at the end?
//     int a = 1, b = 2;
//     int& r = a;
//     r = b;
//     b = 5;
inline constexpr int answer2 = -1;

// Question 3: what is a at the end?
//     int a = 1;
//     int* p = &a;
//     int* q = p;
//     *q = 7;
//     *p = *p + 1;
inline constexpr int answer3 = -1;

// Question 4: what is a at the end?
//     void change(int* p) { *p = 4; p = nullptr; }
//
//     int a = 1;
//     change(&a);
inline constexpr int answer4 = -1;

// Question 5: what is a at the end?
//     void grow(int n) { n = n * 10; }
//
//     int a = 3;
//     int* p = &a;
//     grow(*p);
inline constexpr int answer5 = -1;

// Question 6: what is v[1] at the end?
//     std::vector<int> v{10, 20, 30};
//     int* p = &v[0];
//     *p = *p + 1;
//     p = p + 1;       // one element further
//     *p = 5;
inline constexpr int answer6 = -1;

// Question 7: what is a + b at the end?
//     int a = 1, b = 2;
//     int* p = &a;
//     int** pp = &p;   // a pointer to a pointer
//     *pp = &b;
//     *p = 10;
inline constexpr int answer7 = -1;
