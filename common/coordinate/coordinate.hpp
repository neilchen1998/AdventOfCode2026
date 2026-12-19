#pragma once

#include <array>
#include <concepts>
#include <cstddef>
#include <cstdlib>
#include <fmt/core.h>
#include <fmt/ranges.h>
#include <stdexcept>
#include <string_view>
#include <utility>
#include <vector>

using GridMap = std::vector<std::string>;

struct Point
{
    size_t row;
    size_t col;

    template <std::integral T, std::integral U>
    constexpr Point(T r, U c) : row(ToSizeT(r)), col(ToSizeT(c))
    {
    }

    auto operator==(const Point& other) const -> bool = default;

    [[nodiscard]] constexpr size_t GetManhattanDist(const Point& other) const noexcept
    {
        const size_t dr = (row > other.row) ? (row - other.row) : (other.row - row);
        const size_t dc = (col > other.col) ? (col - other.col) : (other.col - col);
        return dr + dc;
    }

  private:
    template <std::integral V>
    static constexpr size_t ToSizeT(V val)
    {
        if (!std::in_range<size_t>(val))
        {
            throw std::out_of_range("Point coordinate out of range for size_t");
        }

        return static_cast<size_t>(val);
    }
};

struct PointHash
{
    size_t operator()(const Point& p) const
    {
        size_t h1 = std::hash<size_t> {}(p.row);
        size_t h2 = std::hash<size_t> {}(p.col);

        return h1 ^ (h2 << 1);
    }
};

enum class Direction
{
    Up,
    Left,
    Down,
    Right,
};

template <>
struct fmt::formatter<Point> : fmt::formatter<std::string_view>
{
    auto format(const Point& p, fmt::format_context& ctx) const
    {
        return fmt::format_to(ctx.out(), "({}, {})", p.row, p.col);
    }
};

constexpr std::array<std::pair<int, int>, 4> dirOffsets = {{
    {-1, 0}, // Up
    {0, -1}, // Left
    {1, 0},  // Down
    {0, 1},  // Right
}};

uint64_t FindShortestPath(const GridMap& map, const Point& start, const Point& goal);
