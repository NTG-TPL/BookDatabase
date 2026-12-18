#include <gtest/gtest.h>

#include <algorithm>
#include <functional>
#include <iterator>
#include <limits>
#include <ranges>
#include <string>

#include "comparators.hpp"
#include "filters.hpp"
#include "statistics.hpp"

namespace {

using namespace bookdb;

static_assert(YearBetween(2000, 2000)(Book{"Title", "A", 2000, Genre::Fiction, 4.5, 1}));
static_assert(RatingAbove(4.5)(Book{"Title", "A", 2000, Genre::Fiction, 4.5, 1}));
static_assert(GenreIs(Genre::Fiction)(Book{"Title", "A", 2000, Genre::Fiction, 4.5, 1}));

TEST(BookStatistics, AcceptsAnEmptyDatabase) {
    BookDatabase<> db;

    EXPECT_TRUE(buildAuthorHistogram(db).empty());
    EXPECT_TRUE(buildAuthorHistogramFlat(db).empty());
    EXPECT_TRUE(calculateGenreRatings(db.begin(), db.end()).empty());
    EXPECT_DOUBLE_EQ(calculateAverageRating(db), 0.0);
    EXPECT_TRUE(sampleRandomBooks(db, 3).empty());
    EXPECT_TRUE(getTopNBy(db, 3, comp::LessByRating{}).empty());
    EXPECT_TRUE(filterBooks(db.begin(), db.end(), all_of()).empty());
}

TEST(BookStatistics, CountsAuthorsWithOwningKeysAndCustomOrdering) {
    BookDatabase<> db{{"First", "A", 2000, Genre::Fiction, 3, 1},
                      {"Second", "Z", 2001, Genre::Mystery, 5, 2},
                      {"Third", "A", 2002, Genre::Fiction, 4, 3}};

    const auto histogram = buildAuthorHistogramFlat(db);
    const auto unordered = buildAuthorHistogram(db);
    const auto descending = buildAuthorHistogramFlat(db, std::greater<std::string>{});
    db.Clear();

    ASSERT_EQ(histogram.size(), 2);
    EXPECT_EQ(histogram.at("A"), 2);
    EXPECT_EQ(histogram.at("Z"), 1);
    ASSERT_EQ(unordered.size(), histogram.size());
    EXPECT_TRUE(std::ranges::all_of(histogram, [&unordered](const auto &entry) {
        const auto found = unordered.find(std::string_view{entry.first});
        return found != unordered.end() && found->second == entry.second;
    }));
    EXPECT_EQ(descending.begin()->first, "Z");
    EXPECT_EQ(descending.at("A"), 2);
}

TEST(BookStatistics, CalculatesAveragesWithADistinctSentinel) {
    const BookDatabase<> db{{"First", "A", 2000, Genre::Fiction, 3, 1},
                            {"Second", "B", 2001, Genre::Mystery, 5, 2},
                            {"Third", "A", 2002, Genre::Fiction, 4, 3}};

    const auto ratings =
        calculateGenreRatings(std::counted_iterator(db.begin(), db.end() - db.begin()), std::default_sentinel);
    ASSERT_EQ(ratings.size(), 2);
    EXPECT_DOUBLE_EQ(ratings.at(Genre::Fiction), 3.5);
    EXPECT_DOUBLE_EQ(ratings.at(Genre::Mystery), 5.0);
    EXPECT_DOUBLE_EQ(calculateAverageRating(db), 4.0);
    EXPECT_EQ(db[0].title, "First");
}

TEST(BookStatistics, SamplesWithoutReplacementAndDoesNotReorderBooks) {
    const BookDatabase<> db{{"First", "A", 2000, Genre::Fiction, 3, 1},
                            {"Second", "B", 2001, Genre::Mystery, 5, 2},
                            {"Third", "C", 2002, Genre::Fiction, 4, 3}};

    EXPECT_TRUE(sampleRandomBooks(db, 0).empty());
    const auto sample = sampleRandomBooks(db, 2);
    ASSERT_EQ(sample.size(), 2);
    EXPECT_NE(&sample[0].get(), &sample[1].get());
    EXPECT_TRUE(std::ranges::all_of(sample, [&db](const Book &book) {
        return std::ranges::any_of(db, [&book](const Book &stored) { return &stored == &book; });
    }));

    const auto all = sampleRandomBooks(db, std::numeric_limits<std::size_t>::max());
    ASSERT_EQ(all.size(), db.size());
    EXPECT_EQ(&all[0].get(), &db[0]);
    EXPECT_EQ(&all[1].get(), &db[1]);
    EXPECT_EQ(&all[2].get(), &db[2]);
    EXPECT_EQ(db[0].title, "First");
}

TEST(BookStatistics, PlacesHighestRankedBooksFirstAndReturnsStoredReferences) {
    BookDatabase<> db{{"First", "A", 2000, Genre::Fiction, 3, 1},
                      {"Second", "B", 2001, Genre::Mystery, 5, 2},
                      {"Third", "C", 2002, Genre::Fiction, 4, 3}};

    EXPECT_TRUE(getTopNBy(db, 0, comp::LessByRating{}).empty());
    EXPECT_EQ(db[0].title, "First");

    const auto top = getTopNBy(db, 2, comp::LessByRating{});
    ASSERT_EQ(top.size(), 2);
    EXPECT_EQ(top[0].get().title, "Second");
    EXPECT_EQ(top[1].get().title, "Third");
    EXPECT_EQ(&top[0].get(), &db[0]);
    EXPECT_EQ(&top[1].get(), &db[1]);

    const auto by_year = getTopNBy(db, std::numeric_limits<std::size_t>::max(),
                                   [](const Book &lhs, const Book &rhs) { return lhs.year < rhs.year; });
    ASSERT_EQ(by_year.size(), db.size());
    EXPECT_EQ(by_year[0].get().title, "Third");
    EXPECT_EQ(by_year[2].get().title, "First");
}

TEST(BookStatistics, AggregatesManyBooksWithRepeatedAuthors) {
    BookDatabase<> db;
    constexpr int book_count = 10'000;
    constexpr int author_count = 100;
    std::ranges::for_each(std::views::iota(0, book_count), [&db](int index) {
        db.EmplaceBack("Title", std::to_string(index % author_count), 2000, Genre::Fiction, 4, 1);
    });

    const auto histogram = buildAuthorHistogramFlat(db);
    ASSERT_EQ(histogram.size(), author_count);
    EXPECT_TRUE(
        std::ranges::all_of(histogram, [](const auto &entry) { return entry.second == book_count / author_count; }));
}

TEST(BookFilters, SupportsInclusiveBoundariesAndComposedPredicates) {
    BookDatabase<> db{{"First", "A", 2000, Genre::Fiction, 4.5, 1},
                      {"Second", "B", 2001, Genre::Mystery, 5, 2},
                      {"Third", "C", 2002, Genre::Fiction, 4.4, 3}};

    const auto matches = filterBooks(
        db.begin(), db.end(), bookdb::all_of(YearBetween(2000, 2000), RatingAbove(4.5), GenreIs(Genre::Fiction)));
    ASSERT_EQ(matches.size(), 1);
    EXPECT_EQ(&matches[0].get(), &db[0]);

    const auto either = filterBooks(std::counted_iterator(db.begin(), 2), std::default_sentinel,
                                    bookdb::any_of(GenreIs(Genre::Mystery), YearBetween(2000, 2000)));
    ASSERT_EQ(either.size(), 2);
    EXPECT_EQ(&either[0].get(), &db[0]);
    EXPECT_EQ(&either[1].get(), &db[1]);

    EXPECT_TRUE(filterBooks(db.begin(), db.end(), YearBetween(2002, 2000)).empty());
    EXPECT_EQ(filterBooks(db.begin(), db.end(), bookdb::all_of()).size(), db.size());
    EXPECT_TRUE(filterBooks(db.begin(), db.end(), bookdb::any_of()).empty());
}

TEST(BookFilters, ShortCircuitsPredicateEvaluation) {
    const Book book{"First", "A", 2000, Genre::Fiction, 4.5, 1};
    const auto unexpected = [](const Book &) {
        ADD_FAILURE() << "The second predicate must be skipped";
        return false;
    };

    EXPECT_FALSE(bookdb::all_of(GenreIs(Genre::Mystery), unexpected)(book));
    EXPECT_TRUE(bookdb::any_of(GenreIs(Genre::Fiction), unexpected)(book));
}

}  // namespace
