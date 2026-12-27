// threads_quiz: solution

#pragma once

// A thread gets COPIES of its arguments, so it changed its own x. That protects you from references to things that
// may be gone by the time the thread runs.
inline constexpr int question_1 = 1;

// std::ref says: I really mean this variable, and I promise that it lives long enough. (Passing plain `n` to a
// function with an `int&` parameter doesn't even compile.) The jthread has joined at the }, so reading n is safe.
inline constexpr int question_2 = 11;

// Deferred work runs when somebody asks for the result. b.get() asks, nobody asks a: it never runs. c starts at
// once, and the destructor of its future waits for it. So b and c ran.
inline constexpr int question_3 = 2;

// The exception travels through the future and comes out of get(), not out of async(). 1 + 500.
inline constexpr int question_4 = 501;

// A future is good for one get(). Use std::shared_future when several threads need the same result.
inline constexpr int question_5 = 3;

// try_to_lock doesn't wait. While `first` holds the mutex the other thread fails (2). After unlock() it is free (10).
inline constexpr int question_6 = 12;
