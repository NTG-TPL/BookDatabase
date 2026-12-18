#include <gtest/gtest.h>

#include <algorithm>
#include <concepts>
#include <deque>
#include <format>
#include <iterator>
#include <ranges>
#include <set>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>

#include "book_database.hpp"
#include "comparators.hpp"

namespace {

using namespace bookdb;

class SingleBookContainer {
public:
    auto begin() { return books_.begin(); }
    auto begin() const { return books_.begin(); }
    auto end() { return books_.end(); }
    auto end() const { return books_.end(); }
    void clear() noexcept { books_.clear(); }

    void push_back(Book &&book) {
        if (!books_.empty()) {
            throw std::length_error{"SingleBookContainer is full"};
        }
        books_.push_back(std::move(book));
    }

private:
    std::vector<Book> books_;
};

template <typename T>
concept HasRvalueAccess =
    requires(T &&db) { std::move(db).GetBooks(); } || requires(T &&db) { std::move(db).GetAuthors(); };

static_assert(GenreFromString("SciFi") == Genre::SciFi);
static_assert(GenreFromString("invalid") == Genre::Unknown);
static_assert(Book{"Title", "Author", 2024, Genre::Mystery, 4.5, 1}.genre == Genre::Mystery);
static_assert(Book{"Title", "Author", 2024, "SciFi", 4.5, 1}.genre == Genre::SciFi);
static_assert(BookContainerLike<std::vector<Book>>);
static_assert(!BookContainerLike<std::deque<Book>>);
static_assert(!BookContainerLike<std::vector<int>>);
static_assert(BookIterator<BookDatabase<>::const_iterator>);
static_assert(BookSentinel<BookDatabase<>::const_iterator, BookDatabase<>::const_iterator>);
static_assert(BookPredicate<decltype([](const Book &book) { return book.rating > 3; })>);
static_assert(BookComparator<comp::LessByRating>);
static_assert(std::same_as<BookDatabase<>::value_type, Book>);
static_assert(std::same_as<BookDatabase<>::reference, Book &>);
static_assert(std::same_as<BookDatabase<>::const_reference, const Book &>);
static_assert(std::ranges::contiguous_range<BookDatabase<>>);
static_assert(std::contiguous_iterator<BookDatabase<>::const_iterator>);
static_assert(!HasRvalueAccess<BookDatabase<>>);

TEST(BookModel, ParsesUnknownGenreAndFormatsFields) {
    const Book book{"Title", "Author", 2024, "invalid", 4.5, 1};
    EXPECT_EQ(book.genre, Genre::Unknown);
    EXPECT_EQ(std::format("{}", book), "Title by Author (2024, Unknown, rating 4.5, read count 1)");
    EXPECT_THROW(static_cast<void>(std::format("{}", static_cast<Genre>(-1))), std::logic_error);
}

TEST(BookDatabase, EmptyAndClearedDatabaseHasEmptyViews) {
    BookDatabase<> db;
    EXPECT_TRUE(db.empty());
    EXPECT_EQ(db.begin(), db.end());
    EXPECT_TRUE(db.GetBooks().empty());
    EXPECT_TRUE(db.GetAuthors().empty());

    db.EmplaceBack("Title", "Author", 2024, Genre::Fiction, 4.5, 1);
    db.Clear();

    EXPECT_TRUE(db.empty());
    EXPECT_TRUE(db.GetBooks().empty());
    EXPECT_TRUE(db.GetAuthors().empty());
}

TEST(BookDatabase, InternsAuthorsFromTemporaryStringsAndDeduplicatesNames) {
    BookDatabase<> db;
    {
        const std::string author = "A name long enough to require allocation";
        const Book book{"First", author, 2024, Genre::Fiction, 4.5, 1};
        db.PushBack(book);
        db.PushBack(Book{"Second", author, 2025, "Mystery", 4.2, 2});
    }

    ASSERT_EQ(db.size(), 2);
    ASSERT_EQ(db.GetAuthors().size(), 1);
    const auto author = db.GetAuthors().find(std::string_view{"A name long enough to require allocation"});
    ASSERT_NE(author, db.GetAuthors().end());
    EXPECT_EQ(db[0].author.data(), author->data());
    EXPECT_EQ(db[1].author.data(), author->data());
}

TEST(BookDatabase, PreservesAuthorAddressesWhenTheIndexGrows) {
    BookDatabase<> db{{"First", "Original author", 2024, Genre::Fiction, 4.5, 1}};
    const char *address = db[0].author.data();
    const auto buckets = db.GetAuthors().bucket_count();
    std::ranges::for_each(std::views::iota(std::size_t{0}, buckets + 1), [&db](auto count) {
        db.EmplaceBack("Another", std::to_string(count), 2025, Genre::Fiction, 4.0, 2);
    });

    EXPECT_GT(db.GetAuthors().bucket_count(), buckets);
    EXPECT_EQ(db[0].author.data(), address);
    EXPECT_EQ(db[0].author, "Original author");
}

TEST(BookDatabase, InternsAuthorBeforeMovingAnExistingBook) {
    Book book{"Author", "", 2024, Genre::Fiction, 4.5, 1};
    book.author = book.title;
    BookDatabase<> db;

    db.EmplaceBack(std::move(book));

    ASSERT_EQ(db.size(), 1);
    EXPECT_EQ(db[0].title, "Author");
    EXPECT_EQ(db[0].author, "Author");
    EXPECT_TRUE(db.GetAuthors().contains("Author"));
}

TEST(BookDatabase, RollsBackAuthorInsertionWhenBookStorageIsFull) {
    BookDatabase<SingleBookContainer> db{{"First", "Original", 2024, Genre::Fiction, 4.5, 1}};

    EXPECT_THROW(db.EmplaceBack("Second", "New author", 2025, Genre::Fiction, 4.5, 1), std::length_error);
    EXPECT_THROW(db.EmplaceBack("Second", "Original", 2025, Genre::Fiction, 4.5, 1), std::length_error);
    EXPECT_THROW(db.PushBack(std::move(db[0])), std::length_error);
    EXPECT_THROW(db.EmplaceBack(std::move(db[0])), std::length_error);

    ASSERT_EQ(db.size(), 1);
    ASSERT_EQ(db.GetAuthors().size(), 1);
    EXPECT_EQ(db[0].title, "First");
    EXPECT_EQ(db[0].author, "Original");
    EXPECT_TRUE(db.GetAuthors().contains("Original"));
}

TEST(BookDatabase, CopyOwnsItsNamesAndCanBeMoved) {
    BookDatabase<> original{{"Title", "Author", 2024, Genre::Fiction, 4.5, 1}};
    BookDatabase<> copy;
    copy = original;

    EXPECT_NE(copy[0].author.data(), original[0].author.data());
    original.Clear();
    EXPECT_EQ(copy[0].author, "Author");

    BookDatabase<> moved(std::move(copy));
    EXPECT_EQ(moved[0].author, "Author");
    EXPECT_TRUE(moved.GetAuthors().contains("Author"));
    // NOLINTNEXTLINE(bugprone-use-after-move)
    EXPECT_TRUE(copy.empty());
    EXPECT_TRUE(copy.GetAuthors().empty());
}

TEST(BookDatabase, SupportsStandardSortingAndConstIteration) {
    BookDatabase<> db{{"Second", "Z", 2024, Genre::SciFi, 4.5, 1}, {"First", "A", 2023, Genre::Fiction, 4.0, 2}};
    std::ranges::sort(db, {}, &Book::author);

    const auto &books = std::as_const(db);
    EXPECT_EQ(books.cbegin()->title, "First");
    EXPECT_EQ(books.crbegin()->title, "Second");
    EXPECT_EQ(books.GetBooks().data(), books.data());
}

TEST(HeterogeneousLookup, AcceptsStringViewsAndLiteralsInOrderedAndHashedContainers) {
    const std::set<std::string, lookup::StringLess> ordered{"Author"};
    EXPECT_TRUE(ordered.contains(std::string_view{"Author"}));

    const BookDatabase<>::AuthorContainer hashed{"Author"};
    EXPECT_TRUE(hashed.contains("Author"));
    EXPECT_TRUE(hashed.contains(std::string_view{"Author"}));
    EXPECT_FALSE(hashed.contains(std::string_view{"Missing"}));
}

}  // namespace
