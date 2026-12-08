#pragma once

#include <concepts>
#include <iterator>
#include <ranges>
#include <type_traits>
#include <utility>

#include "book.hpp"

namespace bookdb {

template <typename T>
concept BookContainerLike =
    std::ranges::contiguous_range<T> && std::ranges::contiguous_range<const T> && std::ranges::common_range<T> &&
    std::ranges::common_range<const T> && std::ranges::sized_range<const T> &&
    std::same_as<std::ranges::range_reference_t<T>, Book &> &&
    std::same_as<std::ranges::range_reference_t<const T>, const Book &> && std::default_initializable<T> &&
    std::is_nothrow_move_constructible_v<T> && std::is_nothrow_move_assignable_v<T> &&
    requires(T &container, Book &&book) {
        container.push_back(std::move(book));
        { container.clear() } noexcept;
    };

template <typename T>
concept BookIterator =
    std::input_iterator<T> && std::same_as<std::iter_value_t<T>, Book> &&
    (std::same_as<std::iter_reference_t<T>, Book &> || std::same_as<std::iter_reference_t<T>, const Book &>);

template <typename S, typename I>
concept BookSentinel = BookIterator<I> && std::sentinel_for<S, I>;

template <typename P>
concept BookPredicate = std::predicate<P &, const Book &>;

template <typename C>
concept BookComparator = std::strict_weak_order<C &, const Book &, const Book &>;

}  // namespace bookdb
