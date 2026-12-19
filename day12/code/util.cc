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
/// @brief Finds the door position along the selected edge
///
/// @param map The maze
/// @param edge Edge selector (Top = 0, Bottom = 1, Left = 2, Right = 3)
/// @return Coordinates of the door
Point FindDoor(const GridMap& map, int edge)
{
    const size_t midRow = map.size() / 2;
    const size_t midCol = map.front().length() / 2;

    const size_t lastRow = map.size() - 1;
    const size_t lastCol = map.front().length() - 1;

    switch (edge)
    {
    case 0:
        return {0, midCol};

    case 1:
        return {lastRow, midCol};

    case 2:
        return {midRow, 0};

    case 3:
        return {midRow, lastCol};
    }

    throw std::invalid_argument("Unknown pipe symbol");
};

///@brief Computes the shortest path distances between every pair of doors in the mundane map
///
///@param mundane The mundane map
///@return A matrix of costs of every pair of doors
DoorMatrix ComputeDoorToDoorCost(const std::vector<std::string>& mundane)
{
    DoorMatrix costs {};
    for (size_t i = 0; i < NUM_OF_EDGES; ++i)
    {
        for (size_t j = 0; j < NUM_OF_EDGES; ++j)
        {
            costs[i][j] = FindShortestPath(mundane, FindDoor(mundane, i), FindDoor(mundane, j));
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

std::vector<Point> GetBoundaryCells(Edge edge, int rows, int cols)
{
    std::vector<Point> cells;

    if (rows <= 0 || cols <= 0)
    {
        return cells;
    }

    switch (edge)
    {
    case Edge::Top:
    {
        cells.reserve(cols);
        for (int c = 0; c < cols; ++c)
        {
            cells.emplace_back(0, c);
        }
        break;
    }

    case Edge::Bottom:
    {
        cells.reserve(cols);
        for (int c = 0; c < cols; ++c)
        {
            cells.emplace_back(rows - 1, c);
        }
        break;
    }

    case Edge::Left:
    {
        cells.reserve(rows);
        for (int r = 0; r < rows; ++r)
        {
            cells.emplace_back(r, 0);
        }
        break;
    }

    case Edge::Right:
    {
        cells.reserve(rows);
        for (int r = 0; r < rows; ++r)
        {
            cells.emplace_back(r, cols - 1);
        }
        break;
    }

    case Edge::Count:
    {
        // Sentinel value; no boundary cells.
        break;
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
        cur.baseCost = ComputeDoorToDoorCost(cur.mundane);
        ctx.symbolToID[cur.symbol] = id;
        if (cur.symbol == 'T')
        {
            ctx.rootID = id;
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
    if (ctx.rootID == -1)
    {
        throw std::runtime_error("Room 'T' not found");
    }

    return ctx;
}
