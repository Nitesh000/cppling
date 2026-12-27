#include "decorator_quiz.hpp"

#include "services.hpp"

#include <doctest/doctest.h>

#include <initializer_list>
#include <memory>
#include <stdexcept>
#include <utility>

namespace {

int db_calls = 0, counted = 0;

ServicePtr db(int failures) {
    db_calls = counted = 0;
    return std::make_unique<Database>(db_calls, failures);
}
ServicePtr cache(ServicePtr s) { return std::make_unique<Cache>(std::move(s)); }
ServicePtr retry(ServicePtr s) { return std::make_unique<Retry>(std::move(s)); }
ServicePtr count(ServicePtr s) { return std::make_unique<Count>(std::move(s), counted); }
ServicePtr limit(int n, ServicePtr s) { return std::make_unique<Limit>(std::move(s), n); }

// Returns whether the last request got an answer.
bool ask(const ServicePtr& s, std::initializer_list<const char*> keys) {
    bool ok = false;
    for (auto* k : keys) {
        try {
            s->get(k);
            ok = true;
        } catch (const std::runtime_error&) {
            ok = false;
        }
    }
    return ok;
}

}  // namespace

TEST_CASE("question 1") {
    ask(cache(db(0)), {"a", "b", "a", "a"});
    CHECK_MESSAGE((answer1 == db_calls), "wrong: which requests can the cache answer on its own?");
}
TEST_CASE("question 2") {
    ask(count(cache(db(0))), {"a", "b", "a", "a"});
    CHECK_MESSAGE((answer2 == counted), "wrong: the counter is the outer layer. What does it know about the cache?");
}
TEST_CASE("question 3") {
    ask(cache(count(db(0))), {"a", "b", "a", "a"});
    CHECK_MESSAGE((answer3 == counted), "wrong: which requests get past the cache?");
}
TEST_CASE("question 4") {
    ask(cache(retry(db(2))), {"a", "a"});
    CHECK_MESSAGE((answer4 == db_calls), "wrong: count the failed calls too, then ask what the second request does");
}
TEST_CASE("question 5") {
    ask(retry(count(db(2))), {"a"});
    CHECK_MESSAGE((answer5 == counted), "wrong: the counter sits between Retry and the database");
}
TEST_CASE("question 6") {
    bool ok = ask(retry(limit(2, db(2))), {"a"});
    CHECK_MESSAGE((answer6 == static_cast<int>(ok)), "wrong: every new attempt goes through the limit");
}
TEST_CASE("question 7") {
    bool ok = ask(limit(2, retry(db(2))), {"a"});
    CHECK_MESSAGE((answer7 == static_cast<int>(ok)), "wrong: how many requests does the limit see this time?");
}
TEST_CASE("question 8") {
    ask(retry(retry(db(100))), {"a"});
    CHECK_MESSAGE((answer8 == db_calls), "wrong: the outer layer repeats everything the inner layer does");
}
