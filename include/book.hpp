#pragma once

#include <algorithm>
#include <array>
#include <format>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>

namespace bookdb {

enum class Genre { Fiction, NonFiction, SciFi, Biography, Mystery, Unknown };

namespace detail {

struct GenreName {
    Genre genre;
    std::string_view name;
};

inline constexpr auto genre_names = std::to_array<GenreName>({
    {Genre::Fiction, "Fiction"},
    {Genre::NonFiction, "NonFiction"},
    {Genre::SciFi, "SciFi"},
    {Genre::Biography, "Biography"},
    {Genre::Mystery, "Mystery"},
    {Genre::Unknown, "Unknown"},
});

}  // namespace detail

constexpr std::string_view GenreToString(Genre genre) {
    const auto entry = std::ranges::find(detail::genre_names, genre, &detail::GenreName::genre);
    if (entry != detail::genre_names.end()) {
        return entry->name;
    }
    throw std::logic_error{"Unsupported bookdb::Genre"};
}

constexpr Genre GenreFromString(std::string_view name) {
    const auto entry = std::ranges::find(detail::genre_names, name, &detail::GenreName::name);
    return entry == detail::genre_names.end() ? Genre::Unknown : entry->genre;
}

struct Book {
    std::string_view author;
    std::string title;
    int year;
    Genre genre;
    double rating;
    int read_count;

    constexpr Book(std::string title, std::string_view author, int year, Genre genre, double rating, int read_count)
        : author(author), title(std::move(title)), year(year), genre(genre), rating(rating), read_count(read_count) {}

    constexpr Book(std::string title, std::string_view author, int year, std::string_view genre, double rating,
                   int read_count)
        : Book(std::move(title), author, year, GenreFromString(genre), rating, read_count) {}
};

}  // namespace bookdb

namespace std {

template <>
struct formatter<bookdb::Genre> : formatter<string_view> {
    auto format(bookdb::Genre genre, format_context &ctx) const {
        return formatter<string_view>::format(bookdb::GenreToString(genre), ctx);
    }
};

template <>
struct formatter<bookdb::Book> {
    constexpr auto parse(format_parse_context &ctx) { return ctx.begin(); }

    auto format(const bookdb::Book &book, format_context &ctx) const {
        return format_to(ctx.out(), "{} by {} ({}, {}, rating {}, read count {})", book.title, book.author, book.year,
                         book.genre, book.rating, book.read_count);
    }
};

}  // namespace std
