#include "metrics_prometheus.hpp"

#include <doctest/doctest.h>

#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

TEST_CASE("counters with labels, sorted") {
    Metrics m;
    m.declare_counter("requests_total", "All requests.");
    m.count("requests_total", {{"method", "GET"}, {"code", "500"}});
    m.count("requests_total", {{"method", "GET"}, {"code", "200"}}, 2);
    m.count("requests_total", {{"code", "200"}, {"method", "GET"}}, 0.5);
    CHECK(m.text() ==
          "# HELP requests_total All requests.\n"
          "# TYPE requests_total counter\n"
          "requests_total{code=\"200\",method=\"GET\"} 2.5\n"
          "requests_total{code=\"500\",method=\"GET\"} 1\n");
}

TEST_CASE("no labels, no braces, and metrics are sorted by name") {
    Metrics m;
    m.declare_counter("b_total", "B.");
    m.declare_counter("a_total", "A.");
    m.count("b_total");
    CHECK(m.text() ==
          "# HELP a_total A.\n# TYPE a_total counter\n"
          "# HELP b_total B.\n# TYPE b_total counter\nb_total 1\n");
}

TEST_CASE("histogram buckets include all smaller ones") {
    Metrics m;
    m.declare_histogram("latency_seconds", "Time.", {0.1, 0.5, 1});
    for (double v : {0.05, 0.1, 0.25, 4.0}) m.observe("latency_seconds", {}, v);
    CHECK(m.text() ==
          "# HELP latency_seconds Time.\n"
          "# TYPE latency_seconds histogram\n"
          "latency_seconds_bucket{le=\"0.1\"} 2\n"
          "latency_seconds_bucket{le=\"0.5\"} 3\n"
          "latency_seconds_bucket{le=\"1\"} 3\n"
          "latency_seconds_bucket{le=\"+Inf\"} 4\n"
          "latency_seconds_sum 4.4\n"
          "latency_seconds_count 4\n");
}

TEST_CASE("histograms have labels too, and le comes last") {
    Metrics m;
    m.declare_histogram("t", "T.", {1});
    m.observe("t", {{"path", "/a"}}, 2);
    m.observe("t", {{"path", "/b"}}, 1);
    CHECK(m.text() ==
          "# HELP t T.\n# TYPE t histogram\n"
          "t_bucket{path=\"/a\",le=\"1\"} 0\nt_bucket{path=\"/a\",le=\"+Inf\"} 1\nt_sum{path=\"/a\"} 2\nt_count{path=\"/a\"} 1\n"
          "t_bucket{path=\"/b\",le=\"1\"} 1\nt_bucket{path=\"/b\",le=\"+Inf\"} 1\nt_sum{path=\"/b\"} 1\nt_count{path=\"/b\"} 1\n");
}

TEST_CASE("special characters in label values can't break the format") {
    Metrics m;
    m.declare_counter("c", "C.");
    m.count("c", {{"path", "a\"b\\c\nd"}});
    const std::string t = m.text();
    CAPTURE(t);
    CHECK(t.find("c{path=\"a\\\"b\\\\c\\nd\"} 1\n") != std::string::npos);
}

TEST_CASE("mistakes are found at once") {
    Metrics m;
    m.declare_counter("c", "C.");
    m.declare_histogram("h", "H.", {1});
    CHECK_THROWS_AS(m.count("unknown"), std::logic_error);
    CHECK_THROWS_AS(m.count("h"), std::logic_error);
    CHECK_THROWS_AS(m.observe("c", {}, 1), std::logic_error);
    CHECK_THROWS_AS(m.count("c", {}, -1), std::invalid_argument);
    CHECK_MESSAGE(m.text() == "# HELP c C.\n# TYPE c counter\n# HELP h H.\n# TYPE h histogram\n", "a refused call leaves no trace; got ", m.text());
}

TEST_CASE("many threads count correctly") {
    Metrics m;
    m.declare_counter("c", "C.");
    std::vector<std::thread> threads;
    for (int i = 0; i < 4; ++i)
        threads.emplace_back([&m] {
            for (int n = 0; n < 1000; ++n) {
                m.count("c");
                if (n % 100 == 0) (void)m.text();
            }
        });
    for (auto& t : threads) t.join();
    CHECK(m.text().find("c 4000\n") != std::string::npos);
}
