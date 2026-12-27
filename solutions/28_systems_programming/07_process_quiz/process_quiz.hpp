// process_quiz: solution

#pragma once

enum class Answer { unknown, yes, no };

// 1. `int x = 1;` then fork. The child does `x = 5` and ends. The parent waits
//    for it, then looks at its own x. What does it see?
// Memory is copied. (Really the pages are shared until somebody writes, which is
// called copy-on-write, but no program can tell the difference.)
inline constexpr int q1_x_in_parent = 1;

// 2. The parent opens an empty file and writes 3 bytes, then forks. The child
//    writes 2 bytes with its copy of the descriptor. The child ends. At which
//    position will the parent's next write go?
// The position belongs to the open file, and both share it. That is why the
// output of `(echo a; echo b) > file` doesn't overwrite itself.
inline constexpr int q2_position = 5;

// 3. A child calls `_exit(259)`. Note that 259 = 256 + 3. What does
//    WEXITSTATUS tell the parent?
// Only 8 bits survive. An exit code of 256 would even look like success.
inline constexpr int q3_exit_status = 3;

// 4. `FILE* f = fopen(...)`, then `fputs("hi", f)`, then fork. Now BOTH processes
//    call `fclose(f)`. How many bytes are in the file?
// "hi" was still in the buffer in memory, and memory is copied, so it is written
// twice. Flush before you fork, and leave children with _exit.
inline constexpr int q4_bytes_in_file = 4;

// 5. A process blocks SIGUSR1, sends itself SIGUSR1 three times, then unblocks
//    it. How many times does its handler run?
// Pending signals are one bit per kind, not a queue. So a handler for SIGCHLD
// must call waitpid in a loop: one signal can stand for many dead children.
inline constexpr int q5_handler_runs = 1;

// 6. A process has a handler for SIGTERM and then calls execvp. Somebody sends
//    SIGTERM to the new program, which never touched signals. Does it survive?
// The handler was a function in the old program, and that is gone. exec resets
// handled signals to the default, which for SIGTERM is: end.
inline constexpr Answer q6_survives_with_handler = Answer::no;

// 7. The same, but before execvp the process IGNORED the signal, with
//    `signal(SIGTERM, SIG_IGN)`. Does the new program survive a SIGTERM?
// "Ignore" needs no code, so it is inherited. This is how `nohup` works.
inline constexpr Answer q7_survives_with_ignore = Answer::yes;

// 8. A process writes into a pipe, but every reading end is closed already. All
//    signals have their default action. Does the process survive the write?
// It gets SIGPIPE, which ends it. Good for `yes | head -1`, bad for a server, so
// servers ignore SIGPIPE and look for the error EPIPE instead.
inline constexpr Answer q8_survives_broken_pipe = Answer::no;
