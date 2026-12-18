#pragma once

#include <algorithm>
#include <cstddef>
#include <flat_map>
#include <flat_set>
#include <functional>
#include <iterator>
#include <numeric>
#include <random>
#include <ranges>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

#include "book_database.hpp"
#include "heterogeneous_lookup.hpp"

namespace bookdb {

template <BookContainerLike T>
auto buildAuthorHistogram(const BookDatabase<T> &cont) {
    std::unordered_map<std::string, std::size_t, lookup::StringHash, lookup::StringEqual> histogram;
    const auto &authors = cont.GetAuthors();
    histogram.reserve(authors.size());
    std::ranges::for_each(authors, [&histogram](const std::string &name) { histogram.try_emplace(name, 0); });
    std::ranges::for_each(
        cont, [&histogram](std::string_view author) { ++histogram.find(author)->second; }, &Book::author);
    return histogram;
}

template <BookContainerLike T, typename Comparator = lookup::StringLess>
auto buildAuthorHistogramFlat(const BookDatabase<T> &cont, Comparator comp = {}) {
    const auto &authors = cont.GetAuthors();
    std::flat_set<std::string, Comparator> names(authors.begin(), authors.end(), comp);
    std::vector<std::size_t> counts(names.size());
    std::flat_map<std::string, std::size_t, Comparator> histogram(std::sorted_unique, std::move(names).extract(),
                                                                  std::move(counts), comp);
    std::ranges::for_each(
        cont,
        [&histogram](std::string_view author) {
            if constexpr (requires { histogram.find(author); }) {
                ++histogram.find(author)->second;
            } else {
                ++histogram.at(std::string{author});
            }
        },
        &Book::author);
    return histogram;
}

template <BookIterator It, BookSentinel<It> Sent>
auto calculateGenreRatings(It first, Sent last) {
    std::flat_map<Genre, std::pair<double, std::size_t>> totals;
    std::ranges::for_each(first, last, [&totals](const Book &book) {
        auto &[sum, count] = totals.try_emplace(book.genre).first->second;
        sum += book.rating;
        ++count;
    });

    std::flat_map<Genre, double> ratings;
    std::ranges::for_each(totals, [&ratings](const auto &entry) {
        const auto &[sum, count] = entry.second;
        ratings.try_emplace(entry.first, sum / static_cast<double>(count));
    });
    return ratings;
}

template <BookContainerLike T>
double calculateAverageRating(const BookDatabase<T> &books) {
    if (books.empty()) {
        return 0.0;
    }
    const auto ratings = books | std::views::transform(&Book::rating);
    const auto sum = std::reduce(ratings.begin(), ratings.end(), 0.0);
    return sum / static_cast<double>(books.size());
}

template <BookContainerLike T>
auto sampleRandomBooks(const BookDatabase<T> &cont, std::size_t num) {
    std::vector<std::reference_wrapper<const Book>> result;
    const auto count = std::min(num, static_cast<std::size_t>(cont.size()));
    if (count != 0) {
        result.reserve(count);
        std::mt19937 generator(std::random_device{}());
        std::ranges::sample(cont.GetBooks(), std::back_inserter(result), static_cast<std::ptrdiff_t>(count), generator);
    }
    return result;
}

template <BookContainerLike T>
auto sampleRandomBooks(const BookDatabase<T> &&cont, std::size_t num) = delete;

template <BookContainerLike T, typename Comparator>
    requires BookComparator<Comparator>
auto getTopNBy(BookDatabase<T> &cont, std::size_t n, Comparator comp) {
    std::vector<std::reference_wrapper<const Book>> result;
    const auto count = std::min(n, static_cast<std::size_t>(cont.size()));
    if (count != 0) {
        result.reserve(count);
        auto books = cont.GetBooks();
        const auto middle = books.begin() + static_cast<std::ptrdiff_t>(count);
        std::ranges::partial_sort(books, middle,
                                  [&comp](const Book &lhs, const Book &rhs) { return std::invoke(comp, rhs, lhs); });
        std::ranges::transform(books.first(count), std::back_inserter(result),
                               [](const Book &book) { return std::cref(book); });
    }
    return result;
}

}  // namespace bookdb
