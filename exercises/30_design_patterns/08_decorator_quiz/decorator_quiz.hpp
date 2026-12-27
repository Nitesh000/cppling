// decorator_quiz: Quiz: which layer comes first?
//
// A DECORATOR has the same interface as the object it wraps, and adds one thing:
// a cache, a retry, a counter. You can put them around each other like the
// layers of an onion, without changing the class in the middle.
//
//     request --> [ Count [ Cache [ Database ] ] ]
//                                  every layer calls the one inside it
//
// Web frameworks call them middleware, gRPC calls them interceptors. The code of
// every layer is simple. But their ORDER changes what the program does, and that
// is a real cause of incidents.
//
// Open services.hpp and read the layers: Database, Cache, Retry, Count, Limit.
// All are written from the outside to the inside:
//     Cache(Retry(Database))   means that a request reaches the cache first.
// `fails 2` means that the first two calls of the database throw.
//
// YOUR TASK: think first, then replace every -1 with your answer.
//
// Check it:  ./cppling check decorator_quiz
// Stuck?     ./cppling hint decorator_quiz

#pragma once

// 1. Cache(Database), no failures. We ask for "a", "b", "a", "a".
//    How often is the database called?
constexpr int answer1 = -1;

// 2. Count(Cache(Database)), no failures, the same four requests.
//    What does the counter show?
constexpr int answer2 = -1;

// 3. Cache(Count(Database)), no failures, the same four requests.
//    What does the counter show?
constexpr int answer3 = -1;

// 4. Cache(Retry(Database)), fails 2. We ask for "a", then "a" again.
//    How often is the database called?
constexpr int answer4 = -1;

// 5. Retry(Count(Database)), fails 2. We ask for "a" once.
//    What does the counter show?
constexpr int answer5 = -1;

// 6. Retry(Limit 2 (Database)), fails 2. We ask for "a" once.
//    1 if an answer comes back, 0 if the caller sees an exception.
constexpr int answer6 = -1;

// 7. Limit 2 (Retry(Database)), fails 2. We ask for "a" once.
//    1 if an answer comes back, 0 if the caller sees an exception.
constexpr int answer7 = -1;

// 8. Retry(Retry(Database)), fails 100. We ask for "a" once.
//    How often is the database called?
constexpr int answer8 = -1;
