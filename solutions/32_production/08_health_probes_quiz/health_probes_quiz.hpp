// health_probes_quiz: solution

#pragma once

// 1. Killed after three failures, and the new process has no deadlock. This is
//    what liveness is made for.
constexpr int answer1 = 1;

// 2. All pods are killed, again and again, and none of them was ill. When the
//    database comes back, everything is cold and starts at the same time.
//    Never check other services in the liveness probe.
constexpr int answer2 = 1;

// 3. Readiness never kills.
constexpr int answer3 = 0;

// 4. Not a single one. All pods left at once, and the users see an error of the
//    load balancer instead of a nice page. So check only what belongs to THIS pod,
//    and handle shared services with timeouts and a circuit breaker.
constexpr int answer4 = 0;

// 5. Yes, and a third of the users see errors. Here a readiness check with the
//    database would have helped. As you see, there is no perfect answer. A good
//    compromise reports "not ready" for problems of the own connection pool only.
constexpr int answer5 = 1;

// 6. It is killed after 3 seconds, needs 5 again, is killed again... a "crash
//    loop", although the program has no bug at all.
constexpr int answer6 = 0;

// 7. In real life use a startupProbe for that.
constexpr int answer7 = 0;

// 8. Two failures are forgiven. Probes shouldn't react to every little hiccup.
constexpr int answer8 = 0;
