// sqlite_index: Look it up instead of reading the whole book
//
// Without an index, the database reads every row of a table to find one. An *index* is like the one at
// the end of a book: sorted, with the places where to look.
//
//     CREATE INDEX by_city ON people (city, name)
//
// Such an index with two columns is sorted by city, and within one city by name. So it helps with
// "WHERE city = ?", with "WHERE city = ? AND name > ?", and with "WHERE city = ? ORDER BY name". It
// doesn't help with "WHERE name = ?" alone. (Think of a phone book: find everybody called Ada!)
//
// It is also useless if you put the column into a calculation: for "WHERE upper(city) = ?" the database
// has to compute the value for every row. Compare the column itself.
//
// Ask the database what it does, by writing EXPLAIN QUERY PLAN in front of the query:
//
//     SCAN orders                                        reads everything
//     SEARCH orders USING INDEX x (customer=?)           goes straight there
//     USE TEMP B-TREE FOR ORDER BY                       has to sort afterwards
//
// YOUR TASK: make all four queries fast: no SCAN of the table and no sorting. Create at most 3 indexes,
// because each one costs time with every INSERT. You may change the queries, but not their results and
// not their parameters.
//
// Check it:  ./cppling check sqlite_index
// Stuck?     ./cppling hint sqlite_index
#pragma once

// The table:
//     orders (id INTEGER PRIMARY KEY, customer INTEGER NOT NULL, day TEXT NOT NULL,
//             state TEXT NOT NULL, total INTEGER NOT NULL)
// A day looks like '2025-03-17'. The state of nearly all orders is 'done', of a few 'open'.

inline constexpr const char* create_indexes = R"(
    CREATE INDEX orders_by_total ON orders (total);
)";

// The newest 10 orders of a customer.
inline constexpr const char* newest_of_customer =
    "SELECT id FROM orders WHERE customer = ? ORDER BY day DESC, id DESC LIMIT 10";

// What a customer has spent altogether.
inline constexpr const char* spent_by_customer =
    "SELECT sum(total) FROM orders WHERE customer = ?";

// The number of orders in a year. The parameter is a text such as '2025'.
inline constexpr const char* orders_in_year =
    "SELECT count(*) FROM orders WHERE substr(day, 1, 4) = ?";

// The orders that somebody still has to work on, the oldest first.
inline constexpr const char* open_orders =
    "SELECT id FROM orders WHERE state = 'open' ORDER BY day, id";
