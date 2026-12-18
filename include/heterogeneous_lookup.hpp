#pragma once

#include <cstddef>
#include <functional>
#include <string_view>

namespace bookdb::lookup {

struct StringLess {
    using is_transparent = void;

    constexpr bool operator()(std::string_view lhs, std::string_view rhs) const noexcept { return lhs < rhs; }
};

struct StringEqual {
    using is_transparent = void;

    constexpr bool operator()(std::string_view lhs, std::string_view rhs) const noexcept { return lhs == rhs; }
};

struct StringHash {
    using is_transparent = void;

    std::size_t operator()(std::string_view value) const noexcept { return std::hash<std::string_view>{}(value); }
};

}  // namespace bookdb::lookup
