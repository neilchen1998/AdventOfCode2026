#include "util.hpp"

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
#include <regex>
#include <sstream>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

#include "common/coordinate/coordinate.hpp"

namespace
{
uint64_t bfsGridMulti(const std::vector<std::string>& grid, const std::vector<Point>& starts, const std::vector<Point>& goals)
{
    if (grid.empty() || grid[0].empty() || starts.empty() || goals.empty())
    {
        return INF;
    }

    int rows = static_cast<int>(grid.size());
    int cols = static_cast<int>(grid[0].size());

    std::vector<std::vector<bool>> isGoal(rows, std::vector<bool>(cols, false));
    for (auto [gr, gc] : goals)
    {
        if (gr >= 0 && gr < rows && gc >= 0 && gc < cols)
        {
            isGoal[gr][gc] = true;
        }
    }

    std::vector<std::vector<uint64_t>> dist(rows, std::vector<uint64_t>(cols, INF));
    std::queue<Point> q;

    for (auto [sr, sc] : starts)
    {
        if (sr >= 0 && sr < rows && sc >= 0 && sc < cols && grid[sr][sc] == '.' && dist[sr][sc] == INF)
        {
            dist[sr][sc] = 0;
            q.push({sr, sc});
        }
    }

    constexpr int dr[4] = {-1, 1, 0, 0};
    constexpr int dc[4] = {0, 0, -1, 1};

    while (!q.empty())
    {
        auto [r, c] = q.front();
        q.pop();

        if (isGoal[r][c])
        {
            return dist[r][c];
        }

        for (int d = 0; d < 4; ++d)
        {
            int nr = r + dr[d];
            int nc = c + dc[d];
            if (nr >= 0 && nr < rows && nc >= 0 && nc < cols && grid[nr][nc] == '.' && dist[nr][nc] == INF)
            {
                dist[nr][nc] = dist[r][c] + 1;
                q.push({nr, nc});
            }
        }
    }

    return INF;
}

/// @brief Finds all open ('.') grid cells along the outer edge selected
///
/// @param grid Two-dimensional character grid where '.' denotes an open cell.
/// @param port Edge selector passed to `edgeCells`.
/// @return std::vector<Point> Coordinates of matching open edge cells.
std::vector<Point> edgeOpenCells(const std::vector<std::string>& grid, int port)
{
    std::vector<Point> cells;
    if (grid.empty() || grid[0].empty())
    {
        return cells;
    }
    int rows = static_cast<int>(grid.size());
    int cols = static_cast<int>(grid[0].size());
    for (auto [r, c] : edgeCells(port, rows, cols))
    {
        if (grid[r][c] == '.')
        {
            cells.emplace_back(r, c);
        }
    }

    return cells;
}

DoorMatrix ComputeMundaneDoorCosts(const std::vector<std::string>& mundane)
{
    DoorMatrix costs {};
    for (size_t i = 0; i < NUM_PORTS; ++i)
    {
        std::vector<Point> starts = edgeOpenCells(mundane, i);
        for (size_t j = 0; j < NUM_PORTS; ++j)
        {
            std::vector<Point> goals = edgeOpenCells(mundane, j);
            costs[i][j] = bfsGridMulti(mundane, starts, goals);
        }
    }
    return costs;
}

///@brief Checks if the given line belows to the mundane section of the blueprint
///
/// A line belows to a mundane section if and only if all characters in that line are either '#' or '.'
///
/// @param line The given line
/// @return TRUE if the given line belows to the mundane section
bool IsMundaneSection(const std::string& line)
{
    return !line.empty() && std::all_of(line.begin(), line.end(), [](char c) { return c == '#' || c == '.'; });
}
} // namespace

std::vector<Point> edgeCells(int port, int rows, int cols)
{
    std::vector<Point> cells;
    if (port == 0)
    {
        cells.reserve(cols);
        for (int c = 0; c < cols; ++c)
        {
            cells.emplace_back(0, c);
        }
    }
    else if (port == 1)
    {
        cells.reserve(cols);
        for (int c = 0; c < cols; ++c)
        {
            cells.emplace_back(rows - 1, c);
        }
    }
    else if (port == 2)
    {
        cells.reserve(rows);
        for (int r = 0; r < rows; ++r)
        {
            cells.emplace_back(r, 0);
        }
    }
    else if (port == 3)
    {
        cells.reserve(rows);
        for (int r = 0; r < rows; ++r)
        {
            cells.emplace_back(r, cols - 1);
        }
    }
    return cells;
}

SolverContext ParseRoom(std::istream& input)
{
    SolverContext ctx;
    std::string line;
    Room cur;
    bool inRoom = false;

    static const std::regex roomLinePattern(R"re(^Room "(.)")re");

    auto flush_room = [&]() {
        // Make sure that we are NOT currently inside a room
        if (!inRoom)
        {
            return;
        }

        // Make sure both recursive and mundane map are not empty
        if (cur.recursive.empty() || cur.mundane.empty())
        {
            throw std::runtime_error("Each room must have both a recursive grid and a mundane grid");
        }

        int id = static_cast<int>(ctx.rooms.size());
        cur.id = id;
        cur.baseCost = ComputeMundaneDoorCosts(cur.mundane);
        ctx.symToId[cur.symbol] = id;
        if (cur.symbol == 'T')
        {
            ctx.rootId = id;
        }
        ctx.rooms.push_back(std::move(cur));

        // Reset the variables for the new upcoming one
        cur = Room {};
        inRoom = false;
    };

    while (std::getline(input, line))
    {
        if (line.empty())
        {
            continue;
        }

        // Use regex to capture the name of the room
        std::smatch match;
        if (std::regex_search(line, match, roomLinePattern))
        {
            flush_room();
            inRoom = true;
            cur.symbol = match[1].str().front();
            continue;
        }

        if (inRoom)
        {
            if (IsMundaneSection(line))
            {
                cur.mundane.push_back(line);
            }
            else
            {
                cur.recursive.push_back(line);
            }
        }
        else
        {
            continue;
        }
    }
    flush_room();

    // Make sure we find the start map
    if (ctx.rootId == -1)
    {
        throw std::runtime_error("Room 'T' not found");
    }

    return ctx;
}
