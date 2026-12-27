// process_quiz: Quiz: processes, files and signals
//
// Read each question, decide, and write your answer into the constant below it.
// The tests really do what the question describes, on your machine, and
// compare. Think before you run them: guessing teaches nothing.
//
// Some reminders:
//   - fork() copies the memory of the process. Open files are not copied: both
//     processes have a descriptor for the SAME open file.
//   - A signal interrupts a process. By default most signals end it. A program
//     can install a handler, ignore a signal (SIG_IGN), or block it for a while.
//   - execvp() replaces the program, but the process stays the same one.
//
// YOUR TASK: answer all eight questions.
//
// Check it:  ./cppling check process_quiz
// Stuck?     ./cppling hint process_quiz

#pragma once

enum class Answer { unknown, yes, no };

// 1. `int x = 1;` then fork. The child does `x = 5` and ends. The parent waits
//    for it, then looks at its own x. What does it see?
inline constexpr int q1_x_in_parent = -1;

// 2. The parent opens an empty file and writes 3 bytes, then forks. The child
//    writes 2 bytes with its copy of the descriptor. The child ends. At which
//    position will the parent's next write go?
inline constexpr int q2_position = -1;

// 3. A child calls `_exit(259)`. Note that 259 = 256 + 3. What does
//    WEXITSTATUS tell the parent?
inline constexpr int q3_exit_status = -1;

// 4. `FILE* f = fopen(...)`, then `fputs("hi", f)`, then fork. Now BOTH processes
//    call `fclose(f)`. How many bytes are in the file?
inline constexpr int q4_bytes_in_file = -1;

// 5. A process blocks SIGUSR1, sends itself SIGUSR1 three times, then unblocks
//    it. How many times does its handler run?
inline constexpr int q5_handler_runs = -1;

// 6. A process has a handler for SIGTERM and then calls execvp. Somebody sends
//    SIGTERM to the new program, which never touched signals. Does it survive?
inline constexpr Answer q6_survives_with_handler = Answer::unknown;

// 7. The same, but before execvp the process IGNORED the signal, with
//    `signal(SIGTERM, SIG_IGN)`. Does the new program survive a SIGTERM?
inline constexpr Answer q7_survives_with_ignore = Answer::unknown;

// 8. A process writes into a pipe, but every reading end is closed already. All
//    signals have their default action. Does the process survive the write?
inline constexpr Answer q8_survives_broken_pipe = Answer::unknown;
