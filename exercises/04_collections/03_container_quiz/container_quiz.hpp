// container_quiz: Quiz: copies, sizes and brackets
//
// In C++, `=` between two containers copies every element. Afterwards there are
// two independent lists. (In Python, Java or JavaScript you would have two names
// for one list.) A reference, written with `&`, is a second name:
//
//     std::string a = "tea";
//     std::string b = a;      // a copy
//     std::string& c = a;     // another name for a
//
// Round and curly brackets can mean different things too. Round ones call a
// constructor, for example "this many copies of that value". Curly ones list
// the elements.
//
// YOUR TASK: read each piece of code, decide what it does, and replace the -1
// with your answer. Don't run the code first: guessing wrong here is how you
// learn. Change only the numbers.
//
// Check it:  ./cppling check container_quiz
// Stuck?     ./cppling hint container_quiz

#pragma once

// Question 1: what is a[0] at the end?
//     std::vector<int> a{1, 2, 3};
//     std::vector<int> b = a;
//     b[0] = 99;
inline constexpr int answer1 = -1;

// Question 2: what is a[0] at the end?
//     std::vector<int> a{1, 2, 3};
//     std::vector<int>& b = a;
//     b[0] = 99;
inline constexpr int answer2 = -1;

// Question 3: what is the sum of all numbers in a at the end?
//     std::vector<int> a{1, 2, 3};
//     for (int n : a) n = 10;
inline constexpr int answer3 = -1;

// Question 4: what is a.size()?
//     std::vector<int> a(4, 2);
inline constexpr int answer4 = -1;

// Question 5: what is a.size()?
//     std::vector<int> a{4, 2};
inline constexpr int answer5 = -1;

// Question 6: what is a.size() at the end?
//     std::vector<int> a(3);
//     a.push_back(7);
inline constexpr int answer6 = -1;

// Question 7: what is a[2] at the end?
//     std::vector<int> a{5, 6, 7};
//     a.resize(2);
//     a.resize(3);
inline constexpr int answer7 = -1;

// Question 8: what is a.size() at the end?
//     std::vector<int> a;
//     a.reserve(100);
//     a.push_back(1);
inline constexpr int answer8 = -1;
