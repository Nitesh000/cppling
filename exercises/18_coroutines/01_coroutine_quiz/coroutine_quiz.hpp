// coroutine_quiz: Quiz: stop and go
//
// A normal function runs from start to end. A coroutine can stop in the middle, give control back to its caller, and
// go on later, with all its local variables still there. To make that possible, they live in a small block of memory
// on the heap, the coroutine frame, instead of on the stack. A function is a coroutine as soon as its body contains
// co_await, co_yield or co_return.
//
//     caller:      f() ........ resume() ............. resume() ...
//     coroutine:       (stop)            line 1, (stop)          line 2, end
//
// `co_await something` asks `something` three questions:
//     await_ready()     Is the result there already? If so, don't stop at all.
//     await_suspend(h)  We have stopped. h is the handle with which somebody can resume us later.
//     await_resume()    We go on. What it returns is the value of the whole co_await expression.
// std::suspend_always always stops, std::suspend_never never does.
//
// YOUR TASK: read walk.hpp, then replace each "?" by the text that ends up in `log`, and -1 by a number.
//
// Check it:  ./cppling check coroutine_quiz
// Stuck?     ./cppling hint coroutine_quiz

#pragma once

#include <string_view>

//     Walk stroll(std::string& log) {
//         log += 'a';
//         co_await std::suspend_always{};
//         log += 'b';
//         co_await std::suspend_never{};
//         log += 'c';
//         co_await std::suspend_always{};
//         log += 'd';
//     }

// 1.  Walk w = stroll(log);
//     log += '1';
//     w.resume();
//     log += '2';
//     w.resume();
//     log += '3';
inline constexpr std::string_view question_1 = "?";

// 2.  How many times is resume() called here?
//     Walk w = stroll(log);
//     while (!w.done()) w.resume();
inline constexpr int question_2 = -1;

//     Walk polite(std::string& log) {
//         Goodbye g{log};
//         log += 'a';
//         co_await std::suspend_always{};
//         log += 'b';
//     }

// 3.  {
//         Walk w = polite(log);
//         w.resume();
//     }
inline constexpr std::string_view question_3 = "?";

// 4.  {
//         Walk w = polite(log);
//         log += '1';
//     }
inline constexpr std::string_view question_4 = "?";

//     Walk curious(std::string& log) {
//         co_await Noisy{log, true};
//         co_await Noisy{log, false};
//     }

// 5.  Walk w = curious(log);
//     w.resume();
//     log += '|';
//     w.resume();
inline constexpr std::string_view question_5 = "?";
