// sockets_quiz: solution
#pragma once

// 1. TCP has no messages. "ab" and "cd" are four bytes in a stream, and recv takes
// whatever is there. It could also be 1, 2 or 3 if the rest is still on its way:
// that is why the next exercises are about putting messages together again.
inline constexpr int question1 = 4;

// 2. UDP keeps the borders: one recv, one packet.
inline constexpr int question2 = 2;

// 3. None. What doesn't fit is thrown away, silently. Use a buffer that is as big
// as the largest packet of your protocol.
inline constexpr int question3 = 0;

// 4. Zero means "end of the stream", like the end of a file. Forgetting this case
// gives a loop that spins forever at 100 % CPU.
inline constexpr int question4 = 0;

// 5. Yes. This "half-close" is how a client says "that was my whole question" while
// it still waits for the answer.
inline constexpr int question5 = 1;

// 6. The network order is big endian: 00 00 00 01.
inline constexpr int question6 = 0;
