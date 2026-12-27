// metrics_prometheus: Numbers for the night shift
//
// Is the service healthy? Logs tell stories about single requests. METRICS tell
// you about all of them: how many, how many failed, how slow. Prometheus is the
// standard tool. Every few seconds it asks your program for /metrics, which is
// plain text:
//
//     # HELP jobs_total Finished jobs.
//     # TYPE jobs_total counter
//     jobs_total{queue="mail"} 17
//
// A COUNTER only goes up. Prometheus itself calculates "per second" from it.
// A HISTOGRAM sorts values into buckets. `le` means "less than or equal", and the
// buckets are CUMULATIVE: each one includes all smaller ones.
//
//     # TYPE size_kb histogram
//     size_kb_bucket{le="1"} 2          values: 0.5  1  3  90
//     size_kb_bucket{le="10"} 3
//     size_kb_bucket{le="+Inf"} 4       always there, all values
//     size_kb_sum 94.5
//     size_kb_count 4
//
// YOUR TASK: write Metrics.
//   count(name, labels, by)            adds to a counter. A negative `by` throws
//                                      std::invalid_argument
//   observe(name, labels, value)       adds a value to a histogram
//   text()                             all metrics, sorted by name, then by labels.
//                                      HELP and TYPE appear once for each metric
//   - a metric has to be declared first, with the right type, otherwise count and
//     observe throw std::logic_error. A declared metric without values prints only
//     its HELP and TYPE lines
//   - labels are written sorted by name: {code="200",method="GET"}. `le` comes
//     last. Without labels there are no braces
//   - in label values, a backslash, a quote and a line break are written as \\ \" \n
//   - numbers are printed with `number` below. Every line ends with '\n'
//   - all functions may be called from several threads
//
// Check it:  ./cppling check metrics_prometheus
// Stuck?     ./cppling hint metrics_prometheus

#pragma once

#include <cstddef>
#include <format>
#include <map>
#include <mutex>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

using Labels = std::map<std::string, std::string>;

inline std::string number(double v) { return std::format("{}", v); }

class Metrics {
public:
    void declare_counter(const std::string& name, const std::string& help) {
        // TODO
    }

    // The bounds are sorted, for example {0.1, 0.5, 1}. +Inf isn't included.
    void declare_histogram(const std::string& name, const std::string& help, std::vector<double> bounds) {
        // TODO
    }

    void count(const std::string& name, const Labels& labels = {}, double by = 1) {
        // TODO
    }

    void observe(const std::string& name, const Labels& labels, double value) {
        // TODO
    }

    std::string text() const {
        // TODO
        return "";
    }

private:
    // TODO
};
