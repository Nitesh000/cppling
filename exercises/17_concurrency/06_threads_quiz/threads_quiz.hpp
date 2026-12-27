// threads_quiz: Quiz: who runs when?
//
// Six short programs, six predictions. Think first, then check. Each wrong answer is worth more than a right one.
//
// YOUR TASK: replace every -1 with the number the program puts into `answer`.
//
// Check it:  ./cppling check threads_quiz
// Stuck?     ./cppling hint threads_quiz

#pragma once

// 1.  int n = 1;
//     auto add = [](int x) { x += 10; };
//     { std::jthread t(add, n); }
//     int answer = n;
inline constexpr int question_1 = -1;

// 2.  int n = 1;
//     auto add = [](int& x) { x += 10; };
//     { std::jthread t(add, std::ref(n)); }
//     int answer = n;
inline constexpr int question_2 = -1;

// 3.  std::atomic<int> calls = 0;
//     {
//         auto a = std::async(std::launch::deferred, [&] { ++calls; });
//         auto b = std::async(std::launch::deferred, [&] { ++calls; });
//         auto c = std::async(std::launch::async, [&] { ++calls; });
//         b.get();
//     }
//     int answer = calls;
inline constexpr int question_3 = -1;

// 4.  int answer = 0;
//     auto f = std::async(std::launch::async, []() -> int { throw 5; });
//     answer += 1;
//     try {
//         answer += f.get();
//         answer += 10;
//     } catch (int n) {
//         answer += n * 100;
//     }
inline constexpr int question_4 = -1;

// 5.  std::promise<int> p;
//     auto f = p.get_future();
//     p.set_value(3);
//     int answer = f.get();
//     if (f.valid()) answer += 10;      // valid(): is there still something to get?
inline constexpr int question_5 = -1;

// 6.  std::mutex m;
//     int answer = 0;
//     {
//         std::unique_lock first(m);
//         std::jthread t([&] {
//             std::unique_lock second(m, std::try_to_lock);
//             if (second.owns_lock()) answer += 1;
//             else answer += 2;
//         });
//         t.join();
//         first.unlock();
//         std::unique_lock third(m, std::try_to_lock);
//         if (third.owns_lock()) answer += 10;
//     }
inline constexpr int question_6 = -1;
