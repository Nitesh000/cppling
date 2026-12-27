// sqlite_index: solution
#pragma once

// Three indexes for four queries:
//
// * (customer, day) serves two of them. Equality columns come first, then the one to sort by. An
//   index also contains the id at its end, so "day DESC, id DESC" is the index read backwards.
// * (day) for the range of a year.
// * The last one is a *partial* index: it contains only the open orders. 50 entries instead of 20000,
//   and it costs nothing when a finished order is inserted. An index on (state, day) works as well, but
//   it is as large as the table, only to find a few rows.
inline constexpr const char* create_indexes = R"(
    CREATE INDEX orders_by_customer_day ON orders (customer, day);
    CREATE INDEX orders_by_day ON orders (day);
    CREATE INDEX open_orders_by_day ON orders (day) WHERE state = 'open';
)";

// Unchanged. Adding `total` to the index would even save looking into the table for the next one (a
// "covering index"). Measure before you pay for that.
inline constexpr const char* newest_of_customer =
    "SELECT id FROM orders WHERE customer = ? ORDER BY day DESC, id DESC LIMIT 10";

inline constexpr const char* spent_by_customer =
    "SELECT sum(total) FROM orders WHERE customer = ?";

// The column stands alone on its side, so the index can be used. Turn "a function of the column equals x"
// into "the column lies between a and b". ?1 uses the same parameter twice. Such a day compares correctly
// as a text because the largest part comes first: the reason to love ISO dates.
inline constexpr const char* orders_in_year =
    "SELECT count(*) FROM orders WHERE day >= ?1 || '-01-01' AND day <= ?1 || '-12-31'";

inline constexpr const char* open_orders =
    "SELECT id FROM orders WHERE state = 'open' ORDER BY day, id";
