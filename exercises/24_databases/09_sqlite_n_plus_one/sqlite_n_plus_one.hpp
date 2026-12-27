// sqlite_n_plus_one: One question instead of a thousand
//
// The code below is easy to read, and correct. It asks for the authors, and then, for each of them, for
// their books. With 1000 authors that makes 1 + 1000 queries, which is why it is called the *N+1
// problem*:
//
//     program --- authors? -------> database
//     program --- books of 1? ----> database        with a database server, each arrow takes
//     program --- books of 2? ----> database        perhaps a millisecond of travelling: a second
//     ...                                           in all, for a few milliseconds of work
//
// It hides well: with the 3 authors on your own computer nobody notices. Libraries that turn tables into
// objects (ORMs) produce it behind your back. It is the most frequent reason for slow pages.
//
// Databases are made for combining tables. Let them do it, with JOIN and GROUP BY:
//
//     SELECT teams.name, count(players.id)
//     FROM teams LEFT JOIN players ON players.team = teams.id       -- LEFT: also teams without players
//     GROUP BY teams.id
//
// YOUR TASK: rewrite the functions with the same results, but with at most one query for `catalogue`, one for
// `top_authors`, and two for `add_books`, however much data there is. (`BEGIN` and `COMMIT` don't count.)
// One INSERT can take many rows: VALUES (?, ?), (?, ?), ... and `s.bind_all(vector)` fills all gaps from a
// vector of texts.
//
// Check it:  ./cppling check sqlite_n_plus_one
// Stuck?     ./cppling hint sqlite_n_plus_one
#pragma once

#include <algorithm>
#include <cstdint>
#include <string>
#include <vector>

#include "db.hpp"

// authors (id INTEGER PRIMARY KEY, name TEXT NOT NULL)
// books   (id INTEGER PRIMARY KEY, author INTEGER NOT NULL REFERENCES authors(id), title TEXT NOT NULL,
//          sold INTEGER NOT NULL)

struct Author {
    std::string name;
    std::vector<std::string> titles;
    bool operator==(const Author&) const = default;
};

// All authors, ordered by name and then id, each with their titles in order. Two different authors may have the
// same name. Authors without books belong to the list.
inline std::vector<Author> catalogue(Database& db) {
    std::vector<Author> result;
    Statement authors(db, "SELECT id, name FROM authors ORDER BY name, id");
    while (authors.step()) {
        Author a{authors.text(1), {}};
        Statement books(db, "SELECT title FROM books WHERE author = ? ORDER BY title");
        books.bind(authors.integer(0));
        while (books.step()) a.titles.push_back(books.text(0));
        result.push_back(a);
    }
    return result;
}

struct Sales {
    std::string name;
    std::int64_t sold = 0;
    bool operator==(const Sales&) const = default;
};

// The `n` authors with the most copies sold, the best first. If equal, by name.
inline std::vector<Sales> top_authors(Database& db, int n) {
    std::vector<Sales> all;
    Statement authors(db, "SELECT id, name FROM authors");
    while (authors.step()) {
        Sales s{authors.text(1), 0};
        Statement books(db, "SELECT sold FROM books WHERE author = ?");
        books.bind(authors.integer(0));
        while (books.step()) s.sold += books.integer(0);
        all.push_back(s);
    }
    std::ranges::sort(all, [](const Sales& a, const Sales& b) { return a.sold != b.sold ? a.sold > b.sold : a.name < b.name; });
    if (all.size() > static_cast<std::size_t>(n)) all.resize(static_cast<std::size_t>(n));
    return all;
}

// Adds books with 0 copies sold, and returns how many there are now. `titles` has at most 1000 entries.
inline std::int64_t add_books(Database& db, std::int64_t author, const std::vector<std::string>& titles) {
    std::int64_t count = 0;
    for (const auto& t : titles) {
        Statement(db, "INSERT INTO books (author, title, sold) VALUES (?, ?, 0)").bind(author, t).run();
    }
    Statement s(db, "SELECT id FROM books");
    while (s.step()) ++count;
    return count;
}
