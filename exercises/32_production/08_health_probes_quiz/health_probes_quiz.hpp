// health_probes_quiz: Quiz: are you alive?
//
// A platform such as Kubernetes asks each copy of your program ("pod") two
// different questions, again and again:
//
//   LIVENESS   "are you alive?"      three times no  -->  the pod is KILLED and
//                                                         started again
//   READINESS  "can you work now?"   three times no  -->  no more requests are
//                                                         sent to it, but it lives
//
// The question to ask yourself: would a restart help? Against a deadlock, yes.
// Against a database that is down, no. Mixing the two up has turned many small
// problems into big ones.
//
// cluster.hpp is a small model of it. A fresh pod needs 5 seconds to warm up, and
// answers nothing during that time. `startup_grace` is a time after each start in
// which the liveness probe doesn't count. In all questions, there are 3 pods that
// have been running and warm for a long time, unless it says something else.
// Yes is 1, no is 0.
//
// YOUR TASK: think first, then replace every -1 with your answer.
//
// Check it:  ./cppling check health_probes_quiz
// Stuck?     ./cppling hint health_probes_quiz

#pragma once

// 1. Pod 0 has a deadlock. Liveness and readiness don't check the database.
//    startup_grace is 10. After 60 seconds: how often was pod 0 restarted?
constexpr int answer1 = -1;

// 2. The database is down for 60 seconds. LIVENESS checks the database, with a
//    startup_grace of 10. Were the healthy pods killed in that time?
constexpr int answer2 = -1;

// 3. The same, but only READINESS checks the database. How many restarts are
//    there in these 60 seconds, all pods together?
constexpr int answer3 = -1;

// 4. Still only readiness checks the database, which is down for 60 seconds.
//    How many of the 3 pods get requests at the end? (Think about a page that
//    doesn't even need the database.)
constexpr int answer4 = -1;

// 5. No probe checks the database. It is down for ONE pod only, because of a
//    network problem. Does this pod still get requests after 60 seconds?
constexpr int answer5 = -1;

// 6. One pod is started and needs 5 seconds to warm up. startup_grace is 0. Has it
//    ever become ready within the first 60 seconds?
constexpr int answer6 = -1;

// 7. The same with a startup_grace of 10. How many restarts are there?
constexpr int answer7 = -1;

// 8. The database is gone for only 2 seconds, and readiness checks it. Does any
//    pod lose its requests?
constexpr int answer8 = -1;
