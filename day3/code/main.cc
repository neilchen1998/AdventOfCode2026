#include <algorithm>
#include <array>
#include <cassert>
#include <compare>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fmt/core.h>
#include <fmt/ranges.h>
#include <fstream>
#include <functional>
#include <iostream>
#include <optional>
#include <ranges>
#include <sstream>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

#define TEST_EQ(actual, expected, ...)                                                                                                               \
    do                                                                                                                                               \
    {                                                                                                                                                \
        auto a = (actual);                                                                                                                           \
        auto e = (expected);                                                                                                                         \
        if (a != e)                                                                                                                                  \
        {                                                                                                                                            \
            std::cerr << fmt::format("Test failed: {} (expected {}, got {})", fmt::format(__VA_ARGS__), e, a) << '\n';                               \
            std::abort();                                                                                                                            \
        }                                                                                                                                            \
    } while (false)

std::string JoinLines(const std::vector<std::string>& lines)
{
    std::string out;
    for (const std::string& line : lines)
    {
        out += line;
        out.push_back('\n');
    }
    return out;
}

struct Position
{
    size_t x;
    size_t y;

    auto operator<=>(const Position&) const = default;
};

template <>
struct fmt::formatter<Position> : fmt::formatter<std::string_view>
{
    auto format(const Position& p, fmt::format_context& ctx) const
    {
        return fmt::format_to(ctx.out(), "({}, {})", p.x, p.y);
    }
};

struct Square
{
    Position p1;
    Position p2;
    Position p3;
    Position p4;

    auto sorted() const
    {
        std::array pts {p1, p2, p3, p4};
        std::ranges::sort(pts);
        return pts;
    }

    bool operator==(const Square& other) const
    {
        return sorted() == other.sorted();
    }
};

struct PositionHash
{
    size_t operator()(const Position& p) const
    {
        size_t seed = 0;

        seed ^= std::hash<size_t> {}(p.x) + 0x9e3779b9 + (seed << 6) + (seed >> 2);

        seed ^= std::hash<size_t> {}(p.y) + 0x9e3779b9 + (seed << 6) + (seed >> 2);

        return seed;
    }
};

struct SquareHash
{
    size_t operator()(const Square& square) const
    {
        size_t seed = 0;

        for (const auto& p : square.sorted())
        {
            seed ^= std::hash<size_t> {}(p.x) + 0x9e3779b9 + (seed << 6) + (seed >> 2);

            seed ^= std::hash<size_t> {}(p.y) + 0x9e3779b9 + (seed << 6) + (seed >> 2);
        }

        return seed;
    }
};

bool IsSquare(const std::vector<std::string>& map, const Position& topLeftPos, size_t len)
{
    // Make sure all four positions are within bound
    if ((topLeftPos.x + len) >= map.size() || (topLeftPos.y + len) >= map[topLeftPos.x].length())
    {
        return false;
    }

    return (map[topLeftPos.x][topLeftPos.y] == '#') && (map[topLeftPos.x + len][topLeftPos.y] == '#') &&
           (map[topLeftPos.x + len][topLeftPos.y + len] == '#') && (map[topLeftPos.x][topLeftPos.y + len] == '#');
}

size_t IsRotatedSquare(const std::vector<std::string>& map, std::unordered_set<Square, SquareHash>& cache, const Position& posA, const Position& posB)
{
    size_t ret = 0;
    int32_t deltaX = posA.x - posB.x;
    int32_t deltaY = posA.y - posB.y;

    auto is_within = [&](size_t x, size_t y) -> bool { return (x >= 0 && x < map.size() && y >= 0 && y < map[x].size()); };
    auto is_hashtag = [&](const Position& p) -> bool { return (map[p.x][p.y] == '#'); };

    // @brief Validates whether two candidate positions form an unvisited '#' pair.
    //
    // @param c First candidate position to check.
    // @param d Second candidate position to check.
    // @return TRUE if both positions are in-bounds '#' cells and unvisited in cache; FALSE otherwise.
    auto try_pair = [&](const Position& c, const Position& d) -> bool {
        return is_within(c.x, c.y) && is_within(d.x, d.y) && is_hashtag(c) && is_hashtag(d) && cache.find({posA, posB, c, d}) == cache.end();
    };

    // Check the first pair
    Position c = {posA.x - deltaY, posA.y + deltaX};
    Position d = {posB.x - deltaY, posB.y + deltaX};

    if (try_pair(c, d))
    {
        ++ret;
        cache.emplace(posA, posB, c, d);
    }

    // Check the second pair
    c = {posA.x + deltaY, posA.y - deltaX};
    d = {posB.x + deltaY, posB.y - deltaX};

    if (try_pair(c, d))
    {
        ++ret;
        cache.emplace(posA, posB, c, d);
    }

    return ret;
}

std::uint64_t SolvePartOne(std::istream& input)
{
    std::uint64_t ret = 0;
    std::vector<std::string> map;

    std::string line;
    while (std::getline(input, line))
    {
        map.push_back(line);
    }

    // fmt::println("Map (first five lines): {}", map);

    for (size_t i = 0; i < map.size(); ++i)
    {
        for (size_t j = 0; j < map[i].length(); ++j)
        {
            for (size_t len = 1; len < map[i].length(); ++len)
            {
                if (IsSquare(map, {i, j}, len))
                {
                    // fmt::println("Found at ({}, {}) len: {}", i, j, len);
                    ++ret;
                }
            }
        }
    }

    return ret;
}

std::uint64_t SolvePartTwo(std::istream& input)
{
    std::uint64_t ret = 0;
    std::vector<std::string> map;
    std::vector<Position> marks;
    std::unordered_set<Square, SquareHash> cache;

    std::string line;
    while (std::getline(input, line))
    {
        if (!line.empty())
        {
            map.push_back(std::move(line));
        }
    }

    // fmt::println("Map (first five lines): {}", map | std::views::take(5));

    // Insert all '#' into a vector
    for (size_t i = 0; i < map.size(); ++i)
    {
        for (size_t j = 0; j < map[i].length(); ++j)
        {
            if (map[i][j] == '#')
            {
                marks.emplace_back(i, j);
            }
        }
    }

    // fmt::println("Marks (first five): {}", marks | std::views::take(5));

    // Loop through all marks by grabbing two marks at a time
    // calculate the two possible posiitons and see if they are both '#'
    for (size_t i = 0; i < marks.size() - 1; ++i)
    {
        for (size_t j = i + 1; j < marks.size(); ++j)
        {
            ret += IsRotatedSquare(map, cache, marks[i], marks[j]);
        }
    }

    return ret;
}

int main()
{
    const std::filesystem::path input_path = "day3/input/day03.txt";
    std::ifstream file {input_path};

    if (!file)
    {
        fmt::println(stderr, "Error: Could not open '{}'\n", input_path.string());
        return 1;
    }

    {
        std::vector<std::string> map1 {"#...#", ".....", ".....", ".....", "#...#"};
        std::vector<std::string> map2 {"#..#", ".##.", ".##.", "#..#"};
        std::vector<std::string> map3 {"#.#.#", ".....", "#.#.#", ".....", "#.#.#"};

        std::vector<std::vector<std::string>> testInputs {map1, map2, map3};
        std::vector<uint8_t> expecteds = {1, 2, 5};

        for (size_t i = 0; i < testInputs.size(); ++i)
        {
            std::istringstream testCase(JoinLines(testInputs[i]));

            TEST_EQ(SolvePartOne(testCase), expecteds[i], "Part One Test case #{}", i);
        }

        fmt::println("Ans one: {}", SolvePartOne(file));
    }

    file.clear();  // clears EOF state
    file.seekg(0); // returns to start of file

    {
        std::vector<std::string> map1 {"#..#..#", ".......", ".......", "#..#..#", ".......", ".......", "#..#..#"};
        std::vector<std::string> map2 {"#.###", ".##.#", "##.##", ".#.#.", ".##.#"};
        std::vector<std::string> map3 {"#######", "#######", "#######", "#######", "#######", "#######", "#######"};

        std::vector<std::vector<std::string>> testInputs {map1, map2, map3};
        std::vector<uint8_t> expecteds = {6, 5, 196};

        for (size_t i = 0; i < testInputs.size(); ++i)
        {
            std::istringstream testCase(JoinLines(testInputs[i]));

            TEST_EQ(SolvePartTwo(testCase), expecteds[i], "Part Two Test case #{}", i);
        }

        fmt::println("Ans two: {}", SolvePartTwo(file));
    }

    return 0;
}
