// metrics_prometheus: solution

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
        std::scoped_lock lock(m_);
        metrics_.try_emplace(name, Metric{help, false, {}, {}});
    }

    void declare_histogram(const std::string& name, const std::string& help, std::vector<double> bounds) {
        std::scoped_lock lock(m_);
        metrics_.try_emplace(name, Metric{help, true, std::move(bounds), {}});
    }

    void count(const std::string& name, const Labels& labels = {}, double by = 1) {
        if (by < 0) throw std::invalid_argument("a counter can only go up");
        std::scoped_lock lock(m_);
        find(name, false).series[labels].sum += by;
    }

    void observe(const std::string& name, const Labels& labels, double value) {
        std::scoped_lock lock(m_);
        Metric& metric = find(name, true);
        Series& s = metric.series[labels];
        s.buckets.resize(metric.bounds.size());
        // Stored cumulative right away. With many buckets one would store single
        // counts and add them up in text(), because observe is called more often.
        for (std::size_t i = 0; i < metric.bounds.size(); ++i)
            if (value <= metric.bounds[i]) ++s.buckets[i];
        s.sum += value;
        ++s.count;
    }

    std::string text() const {
        std::scoped_lock lock(m_);
        std::string out;
        for (auto& [name, metric] : metrics_) {
            out += "# HELP " + name + " " + metric.help + "\n";
            out += "# TYPE " + name + (metric.histogram ? " histogram\n" : " counter\n");
            for (auto& [labels, s] : metric.series) {
                if (!metric.histogram) {
                    out += name + braces(labels) + " " + number(s.sum) + "\n";
                    continue;
                }
                for (std::size_t i = 0; i < metric.bounds.size(); ++i)
                    out += name + "_bucket" + braces(labels, number(metric.bounds[i])) + " " + std::to_string(s.buckets[i]) + "\n";
                out += name + "_bucket" + braces(labels, "+Inf") + " " + std::to_string(s.count) + "\n";
                out += name + "_sum" + braces(labels) + " " + number(s.sum) + "\n";
                out += name + "_count" + braces(labels) + " " + std::to_string(s.count) + "\n";
            }
        }
        return out;
    }

private:
    struct Series {
        double sum = 0;  // for a counter: its value
        long count = 0;
        std::vector<long> buckets;
    };
    struct Metric {
        std::string help;
        bool histogram;
        std::vector<double> bounds;
        std::map<Labels, Series> series;  // a std::map can be a key: it has operator<
    };

    Metric& find(const std::string& name, bool histogram) {
        auto it = metrics_.find(name);
        if (it == metrics_.end() || it->second.histogram != histogram) throw std::logic_error("no such metric of this type: " + name);
        return it->second;
    }

    static std::string escaped(const std::string& s) {
        std::string out;
        for (char c : s) {
            if (c == '\n') out += "\\n";
            else if (c == '"' || c == '\\') out += {'\\', c};
            else out += c;
        }
        return out;
    }

    static std::string braces(const Labels& labels, const std::string& le = "") {
        std::string out;
        for (auto& [k, v] : labels) out += (out.empty() ? "" : ",") + k + "=\"" + escaped(v) + "\"";
        if (!le.empty()) out += (out.empty() ? "" : ",") + ("le=\"" + le + "\"");
        return out.empty() ? "" : "{" + out + "}";
    }

    mutable std::mutex m_;
    std::map<std::string, Metric> metrics_;
};

// Every combination of label values is a time series of its own, and costs memory
// for ever. So never use user ids, emails or full URLs as labels. The library for
// real projects is prometheus-cpp; OpenTelemetry covers metrics, logs and traces.
