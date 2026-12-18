#include <algorithm>
#include <print>

#include "book_database.hpp"
#include "comparators.hpp"
#include "filters.hpp"
#include "statistics.hpp"

using namespace bookdb;

int main() {
    BookDatabase<> db;

    // Add some books
    db.EmplaceBack("1984", "George Orwell", 1949, Genre::SciFi, 4., 190);
    db.EmplaceBack("Animal Farm", "George Orwell", 1945, Genre::Fiction, 4.4, 143);
    db.EmplaceBack("The Great Gatsby", "F. Scott Fitzgerald", 1925, Genre::Fiction, 4.5, 120);
    db.EmplaceBack("To Kill a Mockingbird", "Harper Lee", 1960, Genre::Fiction, 4.8, 156);
    db.EmplaceBack("Pride and Prejudice", "Jane Austen", 1813, Genre::Fiction, 4.7, 178);
    db.EmplaceBack("The Catcher in the Rye", "J.D. Salinger", 1951, Genre::Fiction, 4.3, 112);
    db.EmplaceBack("Brave New World", "Aldous Huxley", 1932, Genre::SciFi, 4.5, 98);
    db.EmplaceBack("Jane Eyre", "Charlotte Brontë", 1847, Genre::Fiction, 4.6, 110);
    db.EmplaceBack("The Hobbit", "J.R.R. Tolkien", 1937, Genre::Fiction, 4.9, 203);
    db.EmplaceBack("Lord of the Flies", "William Golding", 1954, Genre::Fiction, 4.2, 89);
    std::print("Books: {}\n\n", db);

    // Sorts
    std::ranges::sort(db, {}, &Book::author);
    std::print("Books sorted by author: {}\n\n==================\n", db);

    std::ranges::sort(db, {}, &Book::read_count);
    std::print("Books sorted by popularity: {}\n\n==================\n", db);

    if (db.GetAuthors().contains(std::string_view{"George Orwell"})) {
        std::print("Found George Orwell in the author index.\n");
    }

    // Author histogram
    auto histogram = buildAuthorHistogramFlat(db);
    std::print("\nAuthor histogram:\n");
    std::ranges::for_each(histogram, [](const auto &entry) { std::print("- {}: {}\n", entry.first, entry.second); });

    // Ratings
    auto genre_ratings = calculateGenreRatings(db.begin(), db.end());
    std::print("\nAverage ratings by genres:\n");
    std::ranges::for_each(genre_ratings,
                          [](const auto &entry) { std::print("- {}: {:.2f}\n", entry.first, entry.second); });

    auto average_rating = calculateAverageRating(db);
    std::print("Average books rating in library: {}\n", average_rating);

    // Filters
    auto filtered = filterBooks(db.begin(), db.end(), all_of(YearBetween(1900, 1999), RatingAbove(4.5)));
    std::print("\n\nBooks from the 20th century with rating ≥ 4.5:\n");
    std::ranges::for_each(filtered, [](const Book &book) { std::print("{}\n", book); });

    const auto sample = sampleRandomBooks(db, 2);
    std::print("\nRandom sample:\n");
    std::ranges::for_each(sample, [](const Book &book) { std::print("{}\n", book); });

    // Top 3 books
    auto top_books = getTopNBy(db, 3, comp::LessByRating{});
    std::print("\n\nTop 3 books by rating:\n");
    std::ranges::for_each(top_books, [](const Book &book) { std::print("{}\n", book); });
}
