#include "sqlite_job_queue.hpp"

#include <doctest/doctest.h>
#include <unistd.h>

#include <filesystem>
#include <mutex>
#include <set>
#include <string>
#include <thread>
#include <vector>

namespace {
namespace fs = std::filesystem;
struct TempFile {
    fs::path path = fs::temp_directory_path() / ("cppling_jobs_" + std::to_string(::getpid()) + ".db");
    TempFile() { remove(); }
    ~TempFile() { remove(); }
    void remove() {
        for (auto end : {"", "-journal", "-wal", "-shm"}) fs::remove(path.string() + end);
    }
};
struct Fixture {
    Database db{":memory:"};
    JobQueue queue{db};
    // "ready running done dead"
    std::string counts() {
        std::string s;
        for (auto state : {"ready", "running", "done", "dead"}) s += std::to_string(queue.count(state)) + (std::string(state) == "dead" ? "" : " ");
        return s;
    }
    Job claimed(std::int64_t now) {
        auto j = queue.claim(now);
        REQUIRE_MESSAGE(j.has_value(), "expected a job at second " << now);
        return *j;
    }
};
}  // namespace

TEST_CASE_FIXTURE(Fixture, "a job on the good path") {
    CHECK(!queue.claim(0));
    auto id = queue.add("mail", "it's for ada", "", 100);
    CHECK(id > 0);
    CHECK(counts() == "1 0 0 0");
    auto job = claimed(100);
    CHECK(job.id == id);
    CHECK(job.kind == "mail");
    CHECK(job.payload == "it's for ada");
    CHECK(job.attempt == 1);
    CHECK(counts() == "0 1 0 0");
    CHECK_MESSAGE(!queue.claim(101), "the job is taken");
    CHECK(queue.finish(job.id, job.token));
    CHECK(counts() == "0 0 1 0");
    CHECK_MESSAGE(!queue.claim(10'000), "a finished job never comes back");
    CHECK_MESSAGE(!queue.finish(job.id, job.token), "it isn't running any more");
    CHECK(queue.last_error(id) == "");
}

TEST_CASE_FIXTURE(Fixture, "rule 2: the same key is stored once") {
    auto a = queue.add("pay", "1", "order-7", 0);
    CHECK(queue.add("pay", "2", "order-7", 1) == a);
    CHECK(queue.add("pay", "1", "order-8", 1) != a);
    CHECK_MESSAGE(queue.add("pay", "1", "", 1) != queue.add("pay", "1", "", 1), "without a key, each call makes a new job");
    CHECK(counts() == "4 0 0 0");
    auto job = claimed(0);
    CHECK_MESSAGE(job.payload == "1", "the first one counts");
    queue.finish(job.id, job.token);
    CHECK_MESSAGE(queue.add("pay", "1", "order-7", 5) == a, "a finished job still protects its key");
    CHECK(counts() == "3 0 1 0");
}

TEST_CASE_FIXTURE(Fixture, "rule 3: who has waited longest comes first") {
    auto late = queue.add("a", "", "", 50);
    auto early = queue.add("b", "", "", 40);
    auto also_early = queue.add("c", "", "", 40);
    CHECK_MESSAGE(!queue.claim(39), "nothing is ready yet");
    CHECK(claimed(60).id == early);
    CHECK(claimed(60).id == also_early);
    CHECK(claimed(60).id == late);
    CHECK(!queue.claim(60));
}

TEST_CASE_FIXTURE(Fixture, "rule 3: the job of a crashed worker is given out again") {
    auto id = queue.add("a", "", "", 0);
    auto first = claimed(0);
    CHECK(!queue.claim(59));
    queue.add("b", "", "", 61);
    auto second = claimed(65);
    CHECK_MESSAGE(second.id == id, "ready since 60, the end of its lease: before the job from 61");
    CHECK(second.attempt == 2);
    CHECK(second.token != first.token);
    CHECK_MESSAGE(!queue.finish(id, first.token), "the slow worker comes back with an old token");
    CHECK(!queue.fail(id, first.token, "late", 66));
    CHECK(queue.count("running") == 1);
    CHECK_MESSAGE(!queue.claim(60), "the new lease lasts until 125");
    CHECK(queue.finish(id, second.token));
}

TEST_CASE_FIXTURE(Fixture, "a slow worker may finish if nobody has taken over") {
    auto id = queue.add("a", "", "", 0);
    auto job = claimed(0);
    CHECK(queue.finish(id, job.token));
    CHECK(counts() == "0 0 1 0");
}

TEST_CASE_FIXTURE(Fixture, "rule 5: failing, with longer and longer pauses") {
    auto id = queue.add("a", "", "", 0);
    auto job = claimed(0);
    CHECK(queue.fail(id, job.token, "no connection", 5));
    CHECK(counts() == "1 0 0 0");
    CHECK(queue.last_error(id) == "no connection");
    CHECK_MESSAGE(!queue.claim(14), "a pause of 10 seconds from second 5");
    job = claimed(15);
    CHECK(job.attempt == 2);
    CHECK(queue.fail(id, job.token, "still none", 20));
    CHECK(!queue.claim(39));
    job = claimed(40);
    CHECK(job.attempt == 3);
    CHECK(queue.fail(id, job.token, "enough", 41));
    CHECK(counts() == "0 0 0 1");
    CHECK(queue.last_error(id) == "enough");
    CHECK(!queue.claim(100'000));
    CHECK_MESSAGE(!queue.fail(id, job.token, "again", 42), "it isn't running any more");
}

TEST_CASE("rule 5: the pauses double") {
    Database db(":memory:");
    JobQueue queue(db, {.max_attempts = 6, .lease = 60});
    auto id = queue.add("a", "", "", 0);
    std::int64_t now = 0;
    for (int pause : {10, 20, 40, 80, 160}) {
        CAPTURE(pause);
        auto job = queue.claim(now);
        REQUIRE(job.has_value());
        queue.fail(id, job->token, "x", now);
        CHECK(!queue.claim(now + pause - 1));
        now += pause;
    }
    CHECK(queue.claim(now).has_value());
}

TEST_CASE_FIXTURE(Fixture, "rule 4: a job that kills its workers dies in the end") {
    auto id = queue.add("poison", "", "", 0);
    for (int i = 0; i < 3; ++i) CHECK(claimed(i * 60).attempt == i + 1);
    CHECK_MESSAGE(!queue.claim(179), "the last lease is still running");
    CHECK(counts() == "0 1 0 0");
    CHECK(!queue.claim(180));
    CHECK(counts() == "0 0 0 1");
    CHECK(queue.last_error(id) == "lease expired");
}

TEST_CASE_FIXTURE(Fixture, "rule 4: a dead job doesn't hide the one behind it") {
    queue.add("poison", "", "", 0);
    for (int i = 0; i < 3; ++i) claimed(i * 60);
    auto next = queue.add("fine", "", "", 190);
    CHECK(claimed(200).id == next);
    CHECK(counts() == "0 1 0 1");
}

TEST_CASE_FIXTURE(Fixture, "rule 7: retry_dead") {
    auto id = queue.add("a", "", "", 0);
    for (int i = 0; i < 3; ++i) claimed(i * 60);
    queue.claim(180);
    REQUIRE(queue.count("dead") == 1);
    CHECK(queue.retry_dead(500) == 1);
    CHECK(queue.retry_dead(500) == 0);
    CHECK(!queue.claim(499));
    auto job = claimed(500);
    CHECK(job.id == id);
    CHECK(job.attempt == 1);
}

TEST_CASE_FIXTURE(Fixture, "rule 7: an old token stays worthless after retry_dead") {
    auto id = queue.add("a", "", "", 0);
    std::vector<Job> old;
    for (int i = 0; i < 3; ++i) old.push_back(claimed(i * 60));
    queue.claim(180);
    queue.retry_dead(500);
    auto job = claimed(500);
    for (auto& o : old) CHECK_MESSAGE(!queue.finish(id, o.token), "a token must never be used a second time");
    CHECK(queue.finish(id, job.token));
}

TEST_CASE("rule 1: after a crash, everything is still there") {
    TempFile file;
    std::int64_t id, token;
    {
        Database db(file.path.string());
        JobQueue queue(db);
        id = queue.add("a", "important", "k", 0);
        token = queue.claim(0)->token;
        queue.add("b", "", "", 1);
    }
    Database db(file.path.string());
    JobQueue queue(db);
    CHECK(queue.count("running") == 1);
    CHECK(queue.count("ready") == 1);
    CHECK(queue.add("a", "", "k", 5) == id);
    CHECK(queue.finish(id, token));
}

TEST_CASE("rule 3: several workers with their own connections share the work") {
    TempFile file;
    constexpr int jobs = 60;
    {
        Database db(file.path.string());
        JobQueue queue(db);
        for (int i = 0; i < jobs; ++i) queue.add("a", std::to_string(i), "", 0);
    }
    std::mutex m;
    std::multiset<std::string> done;
    std::vector<std::string> errors;
    {
        std::vector<std::jthread> workers;
        for (int w = 0; w < 4; ++w)
            workers.emplace_back([&] {
                try {
                    Database db(file.path.string());
                    db.exec("PRAGMA synchronous = OFF; PRAGMA busy_timeout = 8000");
                    JobQueue queue(db);
                    while (auto job = queue.claim(0)) {
                        bool ok = queue.finish(job->id, job->token);
                        std::scoped_lock lock(m);
                        done.insert(job->payload);
                        if (!ok) errors.push_back("finish refused a job that had just been claimed");
                    }
                } catch (const std::exception& e) {
                    std::scoped_lock lock(m);
                    errors.push_back(e.what());
                }
            });
    }
    CHECK_MESSAGE(errors.empty(), "the first problem: " << (errors.empty() ? "" : errors[0]));
    CHECK(done.size() == jobs);
    CHECK_MESSAGE(std::set(done.begin(), done.end()).size() == jobs, "some jobs were done twice, others never");
}
