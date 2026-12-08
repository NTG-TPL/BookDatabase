#pragma once

#include <compare>

#include "book.hpp"

namespace bookdb::comp {

struct LessByRating {
    constexpr bool operator()(const Book &lhs, const Book &rhs) const {
        return std::weak_order(lhs.rating, rhs.rating) < 0;
    }
};

}  // namespace bookdb::comp
