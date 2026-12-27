// sockets_quiz: Quiz: what the network promises
//
// Two kinds of sockets carry nearly everything on the internet:
//
//     TCP (SOCK_STREAM): a stream of bytes, like a pipe. Everything arrives, in
//                        order. It knows nothing about messages.
//     UDP (SOCK_DGRAM):  separate packets, like postcards. Each is delivered whole
//                        or not at all, perhaps twice, perhaps in another order.
//
// `recv(fd, buffer, size, 0)` returns how many bytes it put into the buffer. It
// returns -1 for an error, and `errno` then says which one.
//
// YOUR TASK: predict, then replace each -100 with your answer. The tests do all of
// this with real sockets on your computer and compare.
//
// Check it:  ./cppling check sockets_quiz
// Stuck?     ./cppling hint sockets_quiz
#pragma once

// Question 1. A TCP client calls send with "ab", then send with "cd". After both
// have arrived, the server calls recv once, with room for 100 bytes.
// What does recv return?
inline constexpr int question1 = -100;

// Question 2. The same with UDP: the packets "ab" and "cd" have arrived. What does
// one recv with room for 100 bytes return?
inline constexpr int question2 = -100;

// Question 3. A UDP packet of 10 bytes arrives, but recv has room for 4 only and
// returns 4. How many of the other 6 bytes can the next recv still get?
inline constexpr int question3 = -100;

// Question 4. The TCP client has closed its socket and everything it sent has been
// read. What does the server's next recv return?
inline constexpr int question4 = -100;

// Question 5. The TCP client calls shutdown(fd, SHUT_WR): "I have finished sending".
// Can the client still receive an answer from the server? 1 for yes, 0 for no.
inline constexpr int question5 = -100;

// Question 6. The number 1 is stored with htonl(1), the order for the network.
// What is the value of the *first* of its four bytes in memory?
inline constexpr int question6 = -100;
