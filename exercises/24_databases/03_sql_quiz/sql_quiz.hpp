// sql_quiz: Quiz: surprises in SQL
//
// SQL reads like English, and that is why it surprises people. The chief suspect is NULL. It
// doesn't mean zero or empty, it means "unknown". Is one unknown thing equal to another? Unknown!
// And WHERE keeps only those rows for which the condition is *true*.
//
// All questions use these two tables:
//
//     pets                              visits
//     name   kind   age                 pet    cost
//     -----  -----  ----                -----  ----
//     Rex    dog    3                   Rex    20
//     Tom    cat    NULL                Rex    30
//     Mia    cat    5                   Mia    7
//
// YOUR TASK: predict the *one number* that each query returns, and replace the -100. The tests ask
// SQLite.
//
// Check it:  ./cppling check sql_quiz
// Stuck?     ./cppling hint sql_quiz
#pragma once

// Question 1.  SELECT count(*) FROM pets WHERE age = NULL
inline constexpr int question1 = -100;

// Question 2.  SELECT count(*) FROM pets WHERE age <> 3
inline constexpr int question2 = -100;

// Question 3.  SELECT count(age) FROM pets
inline constexpr int question3 = -100;

// Question 4.  SELECT count(*) FROM pets JOIN visits ON visits.pet = pets.name
inline constexpr int question4 = -100;

// Question 5.  SELECT count(*) FROM pets LEFT JOIN visits ON visits.pet = pets.name
inline constexpr int question5 = -100;

// Question 6.  SELECT 7 / 2
inline constexpr int question6 = -100;

// Question 7.  How many rows does this return?
//              SELECT kind, count(*) FROM pets GROUP BY kind HAVING count(*) > 1
inline constexpr int question7 = -100;
