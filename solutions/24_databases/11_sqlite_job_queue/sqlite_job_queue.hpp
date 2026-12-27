// sqlite_job_queue: solution
#pragma once

#include <cstdint>
#include <optional>
#include <string>

#include "db.hpp"

struct Job {
    std::int64_t id = 0;
    std::int64_t token = 0;  // proves that this claim is the newest
    int attempt = 0;
    std::string kind;
    std::string payload;
};

struct QueueOptions {
    int max_attempts = 3;
    std::int64_t lease = 60;
};

class JobQueue {
public:
    // The database lives longer than the queue.
    explicit JobQueue(Database& db, QueueOptions options = {}) : db_(db), options_(options) {
        // `at` has one meaning per state: ready since (ready), or end of the lease (running). So "what can be
        // claimed?" is the same question for both: at <= now.
        // The key is NULL if there is none: UNIQUE allows any number of NULLs.
        // token only ever grows, also over retry_dead. attempts alone would start again at 1.
        db_.exec(R"(CREATE TABLE IF NOT EXISTS jobs (
                        id INTEGER PRIMARY KEY,
                        key TEXT UNIQUE,
                        kind TEXT NOT NULL,
                        payload TEXT NOT NULL,
                        state TEXT NOT NULL DEFAULT 'ready' CHECK (state IN ('ready', 'running', 'done', 'dead')),
                        at INTEGER NOT NULL,
                        attempts INTEGER NOT NULL DEFAULT 0,
                        token INTEGER NOT NULL DEFAULT 0,
                        error TEXT NOT NULL DEFAULT '');
                    CREATE INDEX IF NOT EXISTS jobs_waiting ON jobs (at, id) WHERE state IN ('ready', 'running'))");
    }

    std::int64_t add(const std::string& kind, const std::string& payload, const std::string& key, std::int64_t now) {
        // First try to insert, then look. The other way round, two processes could both look, find nothing,
        // and both insert. nullif makes NULL of an empty key.
        Statement insert(db_, R"(INSERT INTO jobs (key, kind, payload, at) VALUES (nullif(?, ''), ?, ?, ?)
                                 ON CONFLICT (key) DO NOTHING)");
        insert.bind(key, kind, payload, now).run();
        if (db_.changes() == 1) return db_.last_id();
        Statement find(db_, "SELECT id FROM jobs WHERE key = ?");
        find.bind(key).step();
        return find.integer(0);
    }

    std::optional<Job> claim(std::int64_t now) {
        // First bury those whose last lease is over.
        Statement(db_, "UPDATE jobs SET state = 'dead', error = 'lease expired' WHERE state = 'running' AND at <= ? AND attempts >= ?")
            .bind(now, options_.max_attempts)
            .run();
        // Choosing and marking are one single statement, and that makes it safe: SQLite lets only one write at a
        // time. With a SELECT and a later UPDATE, two workers could choose the same job. (In PostgreSQL the
        // choosing part would end with FOR UPDATE SKIP LOCKED.)
        Statement s(db_, R"(UPDATE jobs SET state = 'running', at = ?1 + ?2, attempts = attempts + 1, token = token + 1
                            WHERE id = (SELECT id FROM jobs WHERE state IN ('ready', 'running') AND at <= ?1 ORDER BY at, id LIMIT 1)
                            RETURNING id, token, attempts, kind, payload)");
        if (!s.bind(now, options_.lease).step()) return std::nullopt;
        Job job{s.integer(0), s.integer(1), static_cast<int>(s.integer(2)), s.text(3), s.text(4)};
        s.step();  // run it to its end, so that the change is committed here and errors are seen
        return job;
    }

    // The condition is a part of the UPDATE, so nothing can happen between checking and changing. The number of
    // changed rows is the answer.
    bool finish(std::int64_t id, std::int64_t token) {
        Statement(db_, "UPDATE jobs SET state = 'done' WHERE id = ? AND token = ? AND state = 'running'").bind(id, token).run();
        return db_.changes() == 1;
    }

    bool fail(std::int64_t id, std::int64_t token, const std::string& error, std::int64_t now) {
        // 10 << 0, 10 << 1, 10 << 2, ... On the right side, `attempts` is the old value of the row. min()
        // keeps the shift from running off the end if somebody allows a hundred attempts.
        Statement(db_, R"(UPDATE jobs SET state = iif(attempts >= ?, 'dead', 'ready'), at = ? + (10 << min(attempts - 1, 20)), error = ?
                          WHERE id = ? AND token = ? AND state = 'running')")
            .bind(options_.max_attempts, now, error, id, token)
            .run();
        return db_.changes() == 1;
    }

    int count(const std::string& state) {
        Statement s(db_, "SELECT count(*) FROM jobs WHERE state = ?");
        s.bind(state).step();
        return static_cast<int>(s.integer(0));
    }

    std::string last_error(std::int64_t id) {
        Statement s(db_, "SELECT error FROM jobs WHERE id = ?");
        return s.bind(id).step() ? s.text(0) : "";
    }

    int retry_dead(std::int64_t now) {
        Statement(db_, "UPDATE jobs SET state = 'ready', at = ?, attempts = 0 WHERE state = 'dead'").bind(now).run();
        return db_.changes();
    }

private:
    Database& db_;
    QueueOptions options_;
};

// What this queue promises is "at least once": a worker may do the work and crash before finish(), and then the job
// is done again. "Exactly once" doesn't exist between two systems. So the work itself has to be idempotent: for
// example, give the job's id to the payment service as its idempotency key.
