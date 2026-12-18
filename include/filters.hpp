#pragma once

#include <algorithm>
#include <functional>
#include <iterator>
#include <ranges>
#include <utility>
#include <vector>

#include "book.hpp"
#include "concepts.hpp"

namespace bookdb {

constexpr auto YearBetween(int start, int end) {
    return [start, end](const Book &book) { return start <= book.year && book.year <= end; };
}

constexpr auto RatingAbove(double min_rating) {
    return [min_rating](const Book &book) { return book.rating >= min_rating; };
}

constexpr auto GenreIs(Genre genre) {
    return [genre](const Book &book) { return book.genre == genre; };
}

template <BookPredicate... Preds>
constexpr auto all_of(Preds... preds) {
    return [... tests = std::move(preds)](const Book &book) mutable {
        return (static_cast<bool>(std::invoke(tests, book)) && ...);
    };
}

template <BookPredicate... Preds>
constexpr auto any_of(Preds... preds) {
    return [... tests = std::move(preds)](const Book &book) mutable {
        return (static_cast<bool>(std::invoke(tests, book)) || ...);
    };
}

template <BookIterator It, BookSentinel<It> Sent, BookPredicate Pred>
auto filterBooks(It first, Sent last, Pred pred) {
    std::vector<std::reference_wrapper<const Book>> result;
    auto matches = std::ranges::subrange(first, last) | std::views::as_const | std::views::filter(std::ref(pred));
    std::ranges::transform(matches, std::back_inserter(result), [](const Book &book) { return std::cref(book); });
    return result;
}

}  // namespace bookdb
