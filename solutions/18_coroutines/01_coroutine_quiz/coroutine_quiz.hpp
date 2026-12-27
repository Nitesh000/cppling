// coroutine_quiz: solution

#pragma once

#include <string_view>

// Calling stroll() runs nothing of its body, because initial_suspend stops at once. That is called a lazy coroutine.
// The first resume runs up to the first suspend_always. The second passes suspend_never without stopping.
inline constexpr std::string_view question_1 = "1a2bc3";

// Two suspend_always in the body plus the stop at the beginning: 3 resumes. After the third one it stands at its
// final_suspend, and done() is true. Resuming it again would be undefined behaviour.
inline constexpr int question_2 = 3;

// Destroying a coroutine that is stopped in the middle destroys its local variables. RAII works in coroutines too, so
// locks and files are released. 'b' never runs.
inline constexpr std::string_view question_3 = "ax";

// The body never started, so g was never created and there is nothing to say goodbye to.
inline constexpr std::string_view question_4 = "1";

// The first Noisy is ready: await_suspend isn't called and the coroutine doesn't stop. The second one is not ready: r, s,
// and control goes back to the caller. await_resume runs when the coroutine goes on.
inline constexpr std::string_view question_5 = "rers|e";
