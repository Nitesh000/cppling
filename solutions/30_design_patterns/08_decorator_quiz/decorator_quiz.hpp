// decorator_quiz: solution

#pragma once

// 1. "a" and "b" miss once each. After that the cache answers.
constexpr int answer1 = 2;

// 2. The counter is outside: it sees every request of the users.
constexpr int answer2 = 4;

// 3. The counter is inside: it sees only what the cache lets through. Neither
//    place is wrong. The first measures the demand, the second the load on the
//    database. Good dashboards show both, clearly labelled.
constexpr int answer3 = 2;

// 4. Two failures and one success for the first request. The second one comes
//    from the cache.
constexpr int answer4 = 3;

// 5. Every attempt passes the counter.
constexpr int answer5 = 3;

// 6. The two failed attempts use up the limit. The third is refused, although
//    the database would have answered by now.
constexpr int answer6 = 0;

// 7. The limit sees one request. Three attempts happen behind its back, so it
//    doesn't protect the database from them.
constexpr int answer7 = 1;

// 8. 3 * 3. Retries multiply. With a retry in the browser, in the gateway and
//    in the service, 27 calls hit a database that is already in trouble. That is
//    called a retry storm. Retry in ONE layer only.
constexpr int answer8 = 9;
