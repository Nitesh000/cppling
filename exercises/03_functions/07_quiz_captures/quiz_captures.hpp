// quiz_captures: Quiz: what did the lambda catch?
//
// A copy or the original? With lambdas, this decides what your program does. The rules:
//
//     [x]      copies x at the moment the lambda is CREATED, not when it is called
//     [&x]     refers to the original x, and sees every later change
//
// A copy inside a lambda can't be changed, unless the lambda is marked `mutable`. Then
// it may change its own copy, and it remembers it from call to call.
//
// YOUR TASK: predict what each puzzle returns, and replace every -99. Do it in your head.
// The same puzzles are in quiz_captures_test.cpp, where the computer runs them.
//
// Check it:  ./cppling check quiz_captures
// Stuck?     ./cppling hint quiz_captures

#pragma once

// 1. int x{1};
//    auto f = [x] { return x; };
//    x = 5;
//    return f();
inline constexpr int answer1{-99};

// 2. int x{1};
//    auto f = [&x] { return x; };
//    x = 5;
//    return f();
inline constexpr int answer2{-99};

// 3. int x{10};
//    auto f = [&x](int n) { x += n; };
//    f(1);
//    f(2);
//    return x;
inline constexpr int answer3{-99};

// 4. int x{10};
//    auto f = [x](int n) mutable { x += n; return x; };
//    f(1);
//    f(2);
//    return x;
inline constexpr int answer4{-99};

// 5. The same lambda as in 4, but another last line:
//    int x{10};
//    auto f = [x](int n) mutable { x += n; return x; };
//    f(1);
//    return f(2);
inline constexpr int answer5{-99};

// 6. int x{0};
//    auto count = [x]() mutable { return ++x; };
//    count();
//    count();
//    auto other = count;        // a lambda can be copied
//    count();
//    return other();
inline constexpr int answer6{-99};

// 7. int a{1};
//    int b{1};
//    auto f = [a, &b] { return a * 10 + b; };
//    a = 7;
//    b = 7;
//    return f();
inline constexpr int answer7{-99};
