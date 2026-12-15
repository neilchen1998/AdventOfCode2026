#include "part2.hpp"

#include <algorithm>
#include <array>
#include <cassert>
#include <compare>
#include <cstdarg>
#include <cstddef>
#include <cstdint>
#include <fmt/core.h>
#include <fmt/ranges.h>
#include <fstream>
#include <functional>
#include <iostream>
#include <limits>
#include <numeric>
#include <optional>
#include <queue>
#include <random>
#include <ranges>
#include <regex>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <variant>
#include <vector>

#include "common/coordinate/coordinate.hpp"
#include "util.hpp"

namespace
{
uint32_t CalculateHeuristic(const Positions& positions, const std::vector<std::vector<uint32_t>>& shelterDist, size_t C)
{
    const size_t K = positions.size();

    if (K == 0)
    {
        return 0;
    }

    // Calculate the distance from each robot to each distance
    // d[i][j] represents the distance from robot i to goal j
    std::vector<std::vector<uint32_t>> d(K, std::vector<uint32_t>(K, INF));
    uint32_t minDist = INF;
    uint32_t maxDist = 0;

    for (size_t i = 0; i < K; ++i)
    {
        const size_t cell = positions[i].row * C + positions[i].col;

        for (size_t j = 0; j < K; ++j)
        {
            d[i][j] = shelterDist[j][cell];

            if (d[i][j] != INF)
            {
                maxDist = std::max(maxDist, d[i][j]);
                minDist = std::min(minDist, d[i][j]);
            }
        }
    }

    //
    auto can_match = [&](uint32_t limit) {
        // The assignment
        // assignment[j] represent the robot that is assignment to goal j
        // if the value is -1, that means the goal is not taken
        std::vector<int> assignment(K, -1);

        // A recursive lambda function that uses Kuhn's algorithm to solve the matching in the given bipartite (robot-goal) graph.
        auto augment = [&](auto& self, size_t robot, std::vector<bool>& seen) -> bool {
            // Group (ii): goals
            // Loop through all goals and see if the current robot can reach to them
            for (size_t j = 0; j < K; ++j)
            {
                // Terminal condition
                // If the robot takes more than the limit or the goal has been taken, then return
                if (d[robot][j] > limit || seen[j])
                {
                    continue;
                }

                seen[j] = true;

                // If the goal has not been taken, or we can find another robot for the current goal via recursive function
                // then we take the current goal
                if (assignment[j] == -1 || self(self, assignment[j], seen))
                {
                    assignment[j] = robot;
                    return true;
                }
            }

            // If we've tried all the methods above and still could not find a goal
            // then we return FALSE
            return false;
        };

        // Group (i): robots
        // Check if every robot can reach a goal
        for (size_t i = 0; i < K; ++i)
        {
            std::vector<bool> seen(K, false);

            if (!augment(augment, i, seen))
            {
                return false;
            }
        }

        return true;
    };

    if (!can_match(maxDist))
    {
        return INF;
    }

    // Use binary search to search for the minimum maximum assignment distance
    return first_true<uint32_t>(minDist, maxDist, can_match);
}

/// @brief A comparator that sorts Points in ascending order by row, then by column
auto cmp_row_col = [](const Point& a, const Point& b) -> bool { return std::tie(a.row, a.col) < std::tie(b.row, b.col); };

/// @brief Moves all the robots to a certain direction
///
/// @param map The grid map
/// @param robots The positions of all robots
/// @param dir The command direction
/// @return The new positions of all the robots
Positions Move(const GridMap& map, const Positions& robots, const Direction& dir)
{
    Positions next {robots};

    for (Point& p : next)
    {
        const int16_t r = static_cast<int16_t>(p.row) + dirOffsets[std::to_underlying(dir)].first;
        const int16_t c = static_cast<int16_t>(p.col) + dirOffsets[std::to_underlying(dir)].second;

        if (r < 0 || r >= map.size() || c < 0 || c >= map.front().size() || map[r][c] == '#')
        {
            continue;
        }

        p = {static_cast<size_t>(r), static_cast<size_t>(c)};
    }

    std::sort(next.begin(), next.end(), cmp_row_col);

    return next;
}

///@brief Finds the minimum number of broadcast instructions required to move all robots into distinct shelters.
///
/// @param map The grid map
/// @param starts The positions of all robots
/// @param goals The positions of all shelters
/// @param shelterDist Precomputed shortest-path distances from every walkable cell to each shelter
/// @return The minimum number of broadcast instructions required to place all robots in distinct shelters
uint32_t FindShortestBroadcastPath(const GridMap& map, const Positions& robots, const Positions& goals,
                                   const std::vector<std::vector<uint32_t>>& shelterDist)
{
    const size_t C = map.front().size();

    OpenSet open;
    std::unordered_map<Positions, uint32_t, PositionsHash> bestCost;

    open.push({CalculateHeuristic(robots, shelterDist, C), 0, robots});
    bestCost[robots] = 0;

    while (!open.empty())
    {
        const Node cur {std::move(open.top())};
        open.pop();

        // The terminal condition
        if (cur.positions == goals)
        {
            return cur.g;
        }

        // Check if we have the same state in the unordered map already
        // This check helps to optimize our A* search
        if (auto it = bestCost.find(cur.positions); it == bestCost.end() || it->second != cur.g)
        {
            continue;
        }

        for (const Direction dir : {Direction::Up, Direction::Left, Direction::Down, Direction::Right})
        {
            Positions next = Move(map, cur.positions, dir);

            const uint32_t nextCost = cur.g + 1;

            // Check if we have the same state in the unordered map already
            // or the cost of an existing state is lower than that of the next state
            if (auto it = bestCost.find(next); it != bestCost.end() && it->second <= nextCost)
            {
                continue;
            }

            const uint32_t heuristic = CalculateHeuristic(next, shelterDist, C);

            if (heuristic == INF)
            {
                continue;
            }

            // Update the cost
            bestCost[next] = nextCost;

            // Push the next state to the priority queue
            open.push({static_cast<uint64_t>(nextCost) + heuristic, nextCost, std::move(next)});
        }
    }

    return INF;
}

///@brief Precomputes the shortest path distances from every walkable cell in the grid to each shelter.
///
/// @param map The grid map
/// @param goals The positions of all shelters
/// @return A distance matrix where result[i][cell] is the shortest distance from the specified cell to shelter i
std::vector<std::vector<uint32_t>> CalculateShelterDistances(const GridMap& map, const Positions& goals)
{
    const size_t R = map.size();
    const size_t C = map.front().size();

    std::vector<std::vector<uint32_t>> ret(goals.size(), std::vector<uint32_t>(R * C, INF));

    for (size_t s = 0; s < goals.size(); ++s)
    {
        std::queue<Point> q;

        const Point& start = goals[s];

        ret[s][start.row * C + start.col] = 0;
        q.push(start);

        while (!q.empty())
        {
            Point p = q.front();
            q.pop();

            const uint32_t curDist = ret[s][p.row * C + p.col];

            // Explore all four directions
            for (const auto& dir : dirOffsets)
            {
                const int16_t r = static_cast<int16_t>(p.row) + dir.first;
                const int16_t c = static_cast<int16_t>(p.col) + dir.second;

                if (r < 0 || r >= static_cast<int16_t>(R) || c < 0 || c >= static_cast<int16_t>(C) || map[r][c] == '#')
                {
                    continue;
                }

                const size_t nextIdx = r * C + c;

                // Only update the next node when the total cost is INF or greater than the current path
                if (ret[s][nextIdx] != INF || ret[s][nextIdx] < curDist + 1)
                {
                    continue;
                }

                ret[s][nextIdx] = curDist + 1;
                q.push({static_cast<size_t>(r), static_cast<size_t>(c)});
            }
        }
    }

    return ret;
}
} // namespace

uint64_t SolvePartTwo(std::istream& input)
{
    uint64_t ret = 1;

    const std::vector<GridMap> maps = ParseMaps(input);

    const size_t N = maps.size();

    for (size_t i = 0; i < N; ++i)
    {
        const auto& map = maps[i];

        std::vector<Point> robots = FindAllRobotsCoordinates(map);
        std::vector<Point> goals = FindAllGoalsCoordinates(map);

        std::sort(robots.begin(), robots.end(), cmp_row_col);
        std::sort(goals.begin(), goals.end(), cmp_row_col);

        auto shelterDist = CalculateShelterDistances(map, goals);

        uint32_t minCost = FindShortestBroadcastPath(map, robots, goals, shelterDist);

        // fmt::println("Map #{}: {}", i, minCost);

        ret *= minCost;
    }

    return ret;
}
