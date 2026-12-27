// sqlite_job_queue: Checkpoint: a job queue that survives crashes
//
// Sending mails, making thumbnails, calling a payment service: a web server doesn't do that while the user
// waits. It puts a *job* into a queue, and workers do the work. If the queue lives in memory, all jobs are gone
// after a crash. In a database they are safe. Many companies run exactly this, before they need Kafka.
//
//              add                claim                       finish
//     (new) ---------> ready -------------> running ---------------------> done
//                        ^                    |  |
//                        |   fail, or the     |  |  that was the last attempt
//                        '--- lease is over --'  '-------------------------> dead
//
// What if a worker crashes in the middle of a job? It cannot tell anybody. So a claim is only a *lease* for some
// seconds. When they are over, the job may be claimed again. The slow worker may still be alive, and finish later:
// each claim therefore gets a new token, and only the newest token counts.
//
// The time comes from outside, in seconds, so tests need not wait.
//
// YOUR TASK: write the class. The rules:
//
//  1. The constructor creates the tables it needs, if they don't exist. It may be called by several processes with
//     the same file. All state lives in the database, nothing in the object.
//  2. add(kind, payload, key, now): stores a job, ready at once, and returns its id. If a job with the same key
//     exists already, in whatever state, nothing new is stored and the old id is returned. An empty key means "no
//     key": always a new job.
//  3. claim(now): the job that has been ready the longest (smallest "ready since", then smallest id) becomes running,
//     with a lease until now + lease. Jobs whose lease is over (lease end <= now) count as ready again: ready since
//     the end of their lease. No job may be given to two workers. std::nullopt if there is none.
//  4. Each claim is an attempt (the first is 1). A job whose lease ends after the last attempt isn't given out
//     again: it is dead. Claim has to see to that.
//  5. finish(id, token): the job is done. fail(id, token, error, now): it is ready again after a pause: 10 s after the first
//     attempt, 20 s after the second, 40 s, ... or dead, if that was the last attempt. Both return false and change
//     nothing if the job isn't running with this token.
//  6. count(state) counts the jobs in "ready", "running", "done" or "dead", as they are stored. last_error(id) is the
//     text of the last fail, or "lease expired" if the job died because of its lease. Otherwise it is empty.
//  7. retry_dead(now): all dead jobs become ready, with all attempts anew. Returns how many.
//
// Check it:  ./cppling check sqlite_job_queue
// Stuck?     ./cppling hint sqlite_job_queue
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
        // TODO
    }

    std::int64_t add(const std::string& kind, const std::string& payload, const std::string& key, std::int64_t now) {
        // TODO
        (void)kind, (void)payload, (void)key, (void)now;
        return 0;
    }

    std::optional<Job> claim(std::int64_t now) {
        // TODO
        (void)now;
        return std::nullopt;
    }

    bool finish(std::int64_t id, std::int64_t token) {
        // TODO
        (void)id, (void)token;
        return false;
    }

    bool fail(std::int64_t id, std::int64_t token, const std::string& error, std::int64_t now) {
        // TODO
        (void)id, (void)token, (void)error, (void)now;
        return false;
    }

    int count(const std::string& state) {
        // TODO
        (void)state;
        return 0;
    }

    std::string last_error(std::int64_t id) {
        // TODO
        (void)id;
        return "";
    }

    int retry_dead(std::int64_t now) {
        // TODO
        (void)now;
        return 0;
    }

private:
    Database& db_;
    QueueOptions options_;
};
