#include "sql_quiz.hpp"

#include <doctest/doctest.h>

#include <string>

#include "db.hpp"

namespace {
long ask(const std::string& sql) {
    Database db(":memory:");
    db.exec(R"(CREATE TABLE pets (name TEXT, kind TEXT, age INTEGER);
               INSERT INTO pets VALUES ('Rex', 'dog', 3), ('Tom', 'cat', NULL), ('Mia', 'cat', 5);
               CREATE TABLE visits (pet TEXT, cost INTEGER);
               INSERT INTO visits VALUES ('Rex', 20), ('Rex', 30), ('Mia', 7))");
    Statement s(db, sql);
    REQUIRE(s.step());
    return static_cast<long>(s.integer(0));
}
}  // namespace

TEST_CASE("question 1") {
    bool right = ask("SELECT count(*) FROM pets WHERE age = NULL") == question1;
    CHECK_MESSAGE(right, "question 1: wrong. Is something unknown equal to something unknown?");
}
TEST_CASE("question 2") {
    bool right = ask("SELECT count(*) FROM pets WHERE age <> 3") == question2;
    CHECK_MESSAGE(right, "question 2: wrong. Think about Tom. Do we know that Tom isn't 3?");
}
TEST_CASE("question 3") {
    bool right = ask("SELECT count(age) FROM pets") == question3;
    CHECK_MESSAGE(right, "question 3: wrong. count(*) counts rows. What does count(column) count?");
}
TEST_CASE("question 4") {
    bool right = ask("SELECT count(*) FROM pets JOIN visits ON visits.pet = pets.name") == question4;
    CHECK_MESSAGE(right, "question 4: wrong. There is one row for each pair that fits together");
}
TEST_CASE("question 5") {
    bool right = ask("SELECT count(*) FROM pets LEFT JOIN visits ON visits.pet = pets.name") == question5;
    CHECK_MESSAGE(right, "question 5: wrong. A LEFT JOIN also keeps rows of the left table without a partner");
}
TEST_CASE("question 6") {
    bool right = ask("SELECT 7 / 2") == question6;
    CHECK_MESSAGE(right, "question 6: wrong. What does C++ say to 7 / 2?");
}
TEST_CASE("question 7") {
    bool right = ask("SELECT count(*) FROM (SELECT kind, count(*) FROM pets GROUP BY kind HAVING count(*) > 1)") == question7;
    CHECK_MESSAGE(right, "question 7: wrong. First make one row per kind, then let HAVING throw rows away");
}
