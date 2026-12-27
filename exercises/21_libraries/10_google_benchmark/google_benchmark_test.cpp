#include "google_benchmark.hpp"

#include <benchmark/benchmark.h>
#include <doctest/doctest.h>

#include <string>
#include <vector>

#include "work.hpp"

namespace {

// Keeps the results instead of printing them.
struct Collector : benchmark::BenchmarkReporter {
    std::vector<Run> runs;
    bool ReportContext(const Context&) override { return true; }
    void ReportRuns(const std::vector<Run>& r) override { runs.insert(runs.end(), r.begin(), r.end()); }
};

constexpr int rounds = 40;

benchmark::BenchmarkReporter::Run measure(const std::string& name, void (*f)(benchmark::State&), int size) {
    observed = {};
    benchmark::ClearRegisteredBenchmarks();
    benchmark::RegisterBenchmark(name, f)->Arg(size)->Iterations(rounds);
    Collector collector;
    benchmark::RunSpecifiedBenchmarks(&collector, name);
    REQUIRE(collector.runs.size() == 1);
    return collector.runs[0];
}

// How many items one round processed, according to the benchmark's own report.
double items_per_round(const benchmark::BenchmarkReporter::Run& run) {
    auto it = run.counters.find("items_per_second");
    REQUIRE_MESSAGE(it != run.counters.end(), "the benchmark doesn't report the number of items. Look at SetItemsProcessed");
    return it->second.value * run.cpu_accumulated_time / rounds;
}

}  // namespace

TEST_CASE("BM_count_words prepares once and counts in every round") {
    for (int size : {10, 500}) {
        CAPTURE(size);
        measure("count_words", BM_count_words, size);
        CHECK_MESSAGE(observed.counts == rounds, "count_words should run once per round");
        CHECK_MESSAGE(observed.last_word_count == static_cast<std::size_t>(size), "the text should have state.range(0) words");
        CHECK_MESSAGE(observed.texts_made == 1, "the text was made " << observed.texts_made << " times, so that was measured as well");
    }
}

TEST_CASE("BM_count_words reports its items") {
    CHECK(items_per_round(measure("count_words", BM_count_words, 500)) == doctest::Approx(500));
}

TEST_CASE("BM_sort always sorts unsorted numbers") {
    for (int size : {10, 3000}) {
        CAPTURE(size);
        measure("sort", BM_sort, size);
        CHECK_MESSAGE(observed.sorts == rounds, "sort_numbers should run once per round");
        CHECK_MESSAGE(observed.last_sort_size == static_cast<std::size_t>(size), "there should be state.range(0) numbers");
        CHECK_MESSAGE(observed.sorts_of_sorted_numbers == 0,
                      observed.sorts_of_sorted_numbers << " of " << rounds << " rounds got numbers that were sorted already");
    }
}

TEST_CASE("BM_sort reports its items") {
    CHECK(items_per_round(measure("sort", BM_sort, 3000)) == doctest::Approx(3000));
}
