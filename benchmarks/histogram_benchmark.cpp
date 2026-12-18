#include <benchmark/benchmark.h>

#include <algorithm>
#include <cstddef>
#include <format>
#include <ranges>
#include <string>
#include <utility>
#include <vector>

#include "statistics.hpp"

namespace {

using Database = bookdb::BookDatabase<>;
using Row = std::pair<std::string, std::size_t>;

Database makeBooks(std::size_t book_count, std::size_t author_count) {
    Database db;
    std::ranges::for_each(std::views::iota(std::size_t{0}, book_count), [&](std::size_t index) {
        db.EmplaceBack("Book", std::format("Synthetic author {:06}", index % author_count), 2000,
                       bookdb::Genre::Fiction, 4.0, 0);
    });
    return db;
}

auto flatRows(const Database &db) { return bookdb::buildAuthorHistogramFlat(db) | std::ranges::to<std::vector<Row>>(); }

auto unorderedRows(const Database &db) {
    auto rows = bookdb::buildAuthorHistogram(db) | std::ranges::to<std::vector<Row>>();
    std::ranges::sort(rows, {}, &Row::first);
    return rows;
}

template <typename BuildRows>
void measureHistogram(benchmark::State &state, BuildRows build_rows) {
    const auto db = makeBooks(static_cast<std::size_t>(state.range(0)), static_cast<std::size_t>(state.range(1)));
    if (flatRows(db) != unorderedRows(db)) {
        state.SkipWithError("Histogram results differ");
        return;
    }

    for (auto _ : state) {
        auto rows = build_rows(db);
        auto data = rows.data();
        benchmark::DoNotOptimize(data);
        benchmark::ClobberMemory();
    }
}

void bookDatasets(benchmark::Benchmark *config) {
    config->Args({100'000, 100})
        ->Args({100'000, 95'000})
        ->Args({500'000, 500'000})
        ->Args({1'000'000, 1'000'000})
        ->ArgNames({"books", "authors"})
        ->UseRealTime()
        ->Unit(benchmark::kMillisecond);
}

BENCHMARK_CAPTURE(measureHistogram, Flat, flatRows)->Apply(bookDatasets);
BENCHMARK_CAPTURE(measureHistogram, UnorderedSorted, unorderedRows)->Apply(bookDatasets);

}  // namespace

BENCHMARK_MAIN();
