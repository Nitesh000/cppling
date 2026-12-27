// lazy_views_quiz: Quiz: Who calls my function?
//
// Views are lazy: they do their work when somebody reads an element, and they
// don't remember results. Mostly you don't notice. But if the function in your
// pipeline is slow, prints something, or counts, you should know how often it
// is called.
//
// An imagined loop helps. `for (int x : view)` does this:
//
//     it = view.begin();            // a filter searches its first match here
//     while (it != view.end()) {
//         x = *it;                  // a transform calls its function here
//         ++it;                     // a filter searches its next match here
//     }
//
// YOUR TASK: read each question, think, and replace the -1 with your answer.
// The tests run the real code and compare. Changing one answer at a time and
// explaining the result to yourself teaches the most.
//
// Check it:  ./cppling check lazy_views_quiz
// Stuck?     ./cppling hint lazy_views_quiz

#pragma once

// All questions start with
//     std::vector<int> v{1, 2, 3, 4, 5, 6, 7, 8, 9, 10};
// `square` returns n * n and `even` returns n % 2 == 0. Both count their calls.

// 1.  auto view = v | std::views::transform(square);
//     (nothing else happens)
//     How often was `square` called?
inline constexpr int answer1 = -1;

// 2.  auto view = v | std::views::transform(square);
//     for (int x : view) sum += x;
//     for (int x : view) sum += x;
//     How often was `square` called?
inline constexpr int answer2 = -1;

// 3.  auto view = v | std::views::transform(square);
//     v[0] = 7;
//     What is *view.begin()?
inline constexpr int answer3 = -1;

// 4.  for (int x : v | std::views::transform(square) | std::views::filter(even)) sum += x;
//     How often was `square` called? (The filter has to look at a value to judge
//     it. Then your loop wants the value too.)
inline constexpr int answer4 = -1;

// 5.  for (int x : v | std::views::filter(even) | std::views::transform(square)) sum += x;
//     How often was `square` called?
inline constexpr int answer5 = -1;

// 6.  for (int x : v | std::views::filter(even) | std::views::take(2)) sum += x;
//     How often was `even` called? (Follow the imagined loop until the very end.)
inline constexpr int answer6 = -1;

// 7.  auto view = v | std::views::take(3) | std::views::reverse;
//     What is *view.begin()?
inline constexpr int answer7 = -1;
