// Not part of the task: read it, but don't change it.
#pragma once

#include <map>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>

struct Service {
    virtual ~Service() = default;
    virtual std::string get(const std::string& key) = 0;
};
using ServicePtr = std::unique_ptr<Service>;

// The real thing. The first `failures` calls throw.
struct Database : Service {
    int& calls;
    int failures;
    Database(int& c, int f) : calls(c), failures(f) {}
    std::string get(const std::string& key) override {
        ++calls;
        if (failures > 0) {
            --failures;
            throw std::runtime_error("connection lost");
        }
        return "value of " + key;
    }
};

// Remembers successful answers.
struct Cache : Service {
    ServicePtr inner;
    std::map<std::string, std::string> known;
    explicit Cache(ServicePtr s) : inner(std::move(s)) {}
    std::string get(const std::string& key) override {
        if (auto it = known.find(key); it != known.end()) return it->second;
        return known[key] = inner->get(key);
    }
};

// Tries up to 3 times.
struct Retry : Service {
    ServicePtr inner;
    explicit Retry(ServicePtr s) : inner(std::move(s)) {}
    std::string get(const std::string& key) override {
        for (int attempt = 1;; ++attempt) {
            try {
                return inner->get(key);
            } catch (const std::runtime_error&) {
                if (attempt == 3) throw;
            }
        }
    }
};

// Counts the requests that come by.
struct Count : Service {
    ServicePtr inner;
    int& seen;
    Count(ServicePtr s, int& n) : inner(std::move(s)), seen(n) {}
    std::string get(const std::string& key) override {
        ++seen;
        return inner->get(key);
    }
};

// Refuses everything after `limit` requests.
struct Limit : Service {
    ServicePtr inner;
    int left;
    Limit(ServicePtr s, int limit) : inner(std::move(s)), left(limit) {}
    std::string get(const std::string& key) override {
        if (left == 0) throw std::runtime_error("too many requests");
        --left;
        return inner->get(key);
    }
};
