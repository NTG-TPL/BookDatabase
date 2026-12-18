#pragma once

#include <algorithm>
#include <concepts>
#include <format>
#include <functional>
#include <initializer_list>
#include <iterator>
#include <ranges>
#include <span>
#include <string>
#include <type_traits>
#include <unordered_set>
#include <utility>
#include <vector>

#include "book.hpp"
#include "concepts.hpp"
#include "heterogeneous_lookup.hpp"

namespace bookdb {

template <BookContainerLike BookContainer = std::vector<Book>>
class BookDatabase {
public:
    using value_type = Book;
    using reference = Book &;
    using const_reference = const Book &;
    using iterator = std::ranges::iterator_t<BookContainer>;
    using const_iterator = std::ranges::iterator_t<const BookContainer>;
    using reverse_iterator = std::reverse_iterator<iterator>;
    using const_reverse_iterator = std::reverse_iterator<const_iterator>;
    using difference_type = std::iter_difference_t<iterator>;
    using size_type = std::ranges::range_size_t<const BookContainer>;
    using pointer = Book *;
    using const_pointer = const Book *;
    using AuthorContainer = std::unordered_set<std::string, lookup::StringHash, lookup::StringEqual>;

    BookDatabase() = default;
    ~BookDatabase() = default;

    BookDatabase(std::initializer_list<Book> books) {
        std::ranges::for_each(books, [this](const Book &book) { PushBack(book); });
    }

    BookDatabase(const BookDatabase &other) {
        std::ranges::for_each(other, [this](const Book &book) { PushBack(book); });
    }

    BookDatabase(BookDatabase &&other) noexcept : authors_(std::move(other.authors_)), books_(std::move(other.books_)) {
        other.Clear();
    }

    BookDatabase &operator=(const BookDatabase &other) {
        if (this != &other) {
            *this = BookDatabase(other);
        }
        return *this;
    }

    BookDatabase &operator=(BookDatabase &&other) noexcept {
        if (this != &other) {
            books_ = std::move(other.books_);
            authors_ = std::move(other.authors_);
            other.Clear();
        }
        return *this;
    }

    void Clear() noexcept {
        books_.clear();
        authors_.clear();
    }

    void PushBack(const Book &book) { Append(book); }
    void PushBack(Book &&book) {
        const auto less = std::less<const Book *>{};
        const Book *first = data();
        if (!empty() && !less(&book, first) && less(&book, first + size())) {
            PushBack(std::as_const(book));
            return;
        }
        Append(std::move(book));
    }

    template <typename... Args>
        requires std::constructible_from<Book, Args...>
    void EmplaceBack(Args &&...args) {
        if constexpr (sizeof...(Args) == 1 && (std::same_as<std::remove_cvref_t<Args>, Book> && ...)) {
            PushBack(std::forward<Args>(args)...);
        } else {
            PushBack(Book(std::forward<Args>(args)...));
        }
    }

    iterator begin() { return std::ranges::begin(books_); }
    const_iterator begin() const { return std::ranges::begin(books_); }
    const_iterator cbegin() const { return begin(); }
    iterator end() { return std::ranges::end(books_); }
    const_iterator end() const { return std::ranges::end(books_); }
    const_iterator cend() const { return end(); }

    reverse_iterator rbegin() { return reverse_iterator(end()); }
    const_reverse_iterator rbegin() const { return const_reverse_iterator(end()); }
    const_reverse_iterator crbegin() const { return rbegin(); }
    reverse_iterator rend() { return reverse_iterator(begin()); }
    const_reverse_iterator rend() const { return const_reverse_iterator(begin()); }
    const_reverse_iterator crend() const { return rend(); }

    bool empty() const { return size() == 0; }
    size_type size() const { return std::ranges::size(books_); }
    pointer data() { return std::ranges::data(books_); }
    const_pointer data() const { return std::ranges::data(books_); }
    reference operator[](size_type index) { return GetBooks()[index]; }
    const_reference operator[](size_type index) const { return GetBooks()[index]; }

    std::span<Book> GetBooks() & { return {data(), size()}; }
    std::span<const Book> GetBooks() const & { return {data(), size()}; }
    std::span<const Book> GetBooks() const && = delete;

    const AuthorContainer &GetAuthors() & { return authors_; }
    const AuthorContainer &GetAuthors() const & { return authors_; }
    const AuthorContainer &GetAuthors() const && = delete;

private:
    template <typename T>
    void Append(T &&book) {
        auto author = authors_.find(book.author);
        bool inserted = false;
        if (author == authors_.end()) {
            auto result = authors_.emplace(book.author);
            author = result.first;
            inserted = result.second;
        }

        try {
            Book stored(std::forward<T>(book));
            stored.author = *author;
            books_.push_back(std::move(stored));
        } catch (...) {
            if (inserted) {
                authors_.erase(author);
            }
            throw;
        }
    }

    AuthorContainer authors_;
    BookContainer books_;
};

}  // namespace bookdb

namespace std {

template <bookdb::BookContainerLike Container>
struct formatter<bookdb::BookDatabase<Container>> {
    constexpr auto parse(format_parse_context &ctx) { return ctx.begin(); }

    auto format(const bookdb::BookDatabase<Container> &db, format_context &ctx) const {
        const auto write_line = [](auto out, const auto &value) { return format_to(std::move(out), "- {}\n", value); };
        auto out = format_to(ctx.out(), "BookDatabase (size = {}):\nBooks:\n", db.size());
        out = ranges::fold_left(db, std::move(out), write_line);
        out = format_to(std::move(out), "Authors:\n");
        return ranges::fold_left(db.GetAuthors(), std::move(out), write_line);
    }
};

}  // namespace std
