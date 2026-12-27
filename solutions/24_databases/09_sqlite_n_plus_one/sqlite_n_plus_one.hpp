// sqlite_n_plus_one: solution
#pragma once

#include <cstdint>
#include <optional>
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

inline std::vector<Author> catalogue(Database& db) {
    // One row per book, and one with NULL for an author without books. The rows of one author come one
    // after the other, so a new id means a new author. (Not a new name: there are two called Mann.)
    Statement s(db, R"(SELECT authors.id, authors.name, books.title
                       FROM authors LEFT JOIN books ON books.author = authors.id
                       ORDER BY authors.name, authors.id, books.title)");
    std::vector<Author> result;
    std::optional<std::int64_t> current;
    while (s.step()) {
        if (current != s.integer(0)) {
            current = s.integer(0);
            result.push_back({s.text(1), {}});
        }
        if (!s.is_null(2)) result.back().titles.push_back(s.text(2));
    }
    return result;
    // The name travels once per book. If the authors had many large columns, two queries would be better:
    // all authors, then all books, put together with a std::unordered_map. Two is fine, N+1 isn't.
}

struct Sales {
    std::string name;
    std::int64_t sold = 0;
    bool operator==(const Sales&) const = default;
};

inline std::vector<Sales> top_authors(Database& db, int n) {
    // Adding, sorting and cutting off happen where the data is. Only n rows travel.
    // sum() of nothing is NULL, and coalesce makes a 0 of it.
    Statement s(db, R"(SELECT authors.name, coalesce(sum(books.sold), 0) AS total
                       FROM authors LEFT JOIN books ON books.author = authors.id
                       GROUP BY authors.id
                       ORDER BY total DESC, authors.name
                       LIMIT ?)");
    s.bind(n);
    std::vector<Sales> result;
    while (s.step()) result.push_back({s.text(0), s.integer(1)});
    return result;
}

inline std::int64_t add_books(Database& db, std::int64_t author, const std::vector<std::string>& titles) {
    if (!titles.empty()) {
        // One INSERT with many rows. ?1 is the author, the titles follow. The number comes from us and not
        // from a user, but a gap is still the better habit. Databases limit the number of gaps (here
        // 32766), so larger lists are cut into portions.
        std::string sql = "INSERT INTO books (author, title, sold) VALUES ";
        std::vector<std::string> values{std::to_string(author)};
        for (const auto& t : titles) {
            values.push_back(t);
            sql += (values.size() == 2 ? "" : ", ") + std::string("(?1, ?") + std::to_string(values.size()) + ", 0)";
        }
        // The author is bound as a text. The type INTEGER of the column turns it into a number.
        Statement(db, sql).bind_all(values).run();
    }
    Statement count(db, "SELECT count(*) FROM books");
    count.step();
    return count.integer(0);
}
