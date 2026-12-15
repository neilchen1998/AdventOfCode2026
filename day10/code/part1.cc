#include "part1.hpp"

#include <Eigen/Dense>
#include <algorithm>
#include <array>
#include <cassert>
#include <compare>
#include <cstdarg>
#include <cstddef>
#include <cstdint>
#include <dlib/matrix.h>
#include <dlib/optimization/max_cost_assignment.h>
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
#include <sys/types.h>
#include <type_traits>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <variant>
#include <vector>

#include "common/coordinate/coordinate.hpp"
#include "util.hpp"

uint32_t HungarianMinCost(const std::vector<std::vector<uint32_t>>& cost)
{
    const size_t N = cost.size();

    // Find the max. cost
    uint32_t maxCost = 0;
    for (const auto& row : cost)
    {
        for (uint32_t c : row)
        {
            maxCost = std::max(maxCost, c);
        }
    }

    // Construct the matrix
    // Since dlib can only find the max cost assignment but we want to find the minimal assignment
    // We need to negate the cost values; however we cannot do that directly since we might have UINT_MAX
    // Therefore, we need to negate the cost and then plus the max cost value
    dlib::matrix<__int64_t> profit(N, N);
    for (size_t i = 0; i < N; ++i)
    {
        for (size_t j = 0; j < N; ++j)
        {
            profit(i, j) = -static_cast<__int64_t>(cost[i][j]) + static_cast<__int64_t>(maxCost);
        }
    }

    auto assignment = dlib::max_cost_assignment(profit);

    __uint128_t totalCost = 0;
    for (size_t i = 0; i < N; ++i)
    {
        totalCost += cost[i][assignment[i]];
    }

    if (totalCost > UINT64_MAX)
    {
        throw std::overflow_error("Minimum assignment cost exceeds uint64_t");
    }

    return static_cast<uint32_t>(totalCost);
}

uint32_t FindShortestPath(const GridMap& map, const Point& start, const Point& goal)
{
    const size_t R = map.size();
    const size_t C = map.front().length();

    uint32_t ret = std::numeric_limits<uint32_t>::max();

    std::vector<std::vector<bool>> visited(R, std::vector<bool>(C, false));
    std::vector<Point> cur {start};

    auto dfs = [&](auto& self, Point cur, uint32_t curStepCnt) {
        if (curStepCnt >= ret)
        {
            return;
        }

        uint64_t manhattanDist = goal.GetManhattanDist(cur);
        if (curStepCnt + manhattanDist >= ret)
        {
            return;
        }

        if (cur == goal)
        {
            ret = curStepCnt;
            return;
        }

        for (const auto& dir : dirOffsets)
        {
            const int16_t u = static_cast<int16_t>(cur.row) + dir.first;
            const int16_t v = static_cast<int16_t>(cur.col) + dir.second;

            if (u < 0 || u >= R || v < 0 || u >= C || map[u][v] == '#')
            {
                continue;
            }

            Point next {static_cast<size_t>(u), static_cast<size_t>(v)};

            if (visited[next.row][next.col])
            {
                continue;
            }

            visited[next.row][next.col] = true;
            self(self, next, curStepCnt + 1);
            visited[next.row][next.col] = false;
        }
    };

    visited[start.row][start.col] = true;
    dfs(dfs, start, 0);

    return ret;
}

uint64_t SolvePartOne(std::istream& input)
{
    // There are N numbers of robots and there are M numbers of jobs
    // We need to find the optimal solution such that it takes the least amount of time in total
    // We are using Hungarian algorithm to find minimum-cost assignment
    uint64_t ret = 1;

    const std::vector<GridMap> maps = ParseMaps(input);

    const size_t N = maps.size();

    // fmt::println("Map size: {}", N);
    // fmt::println("Map #1:\n{}", maps.front());

    for (size_t i = 0; i < N; ++i)
    {
        const auto& map = maps[i];

        const std::vector<Point> robots = FindAllRobotsCoordinates(map);
        const std::vector<Point> goals = FindAllGoalsCoordinates(map);
        const size_t numOfRobots = robots.size();
        const size_t numOfGoals = goals.size();
        std::vector<std::vector<uint32_t>> cost(numOfRobots, std::vector<uint32_t>(numOfGoals));

        for (size_t j = 0; j < numOfRobots; ++j)
        {
            for (size_t k = 0; k < numOfGoals; ++k)
            {
                uint32_t steps = FindShortestPath(map, robots[j], goals[k]);

                cost[j][k] = steps;

                // fmt::print("Robot #{} => Goal #{}", robots[i], goals[j]);
                // fmt::println("Robot #{} => Goal #{}: {}", i, j, steps);
            }
        }

        uint32_t minCost = HungarianMinCost(cost);

        fmt::println("Minimal cost @ map #{}: {}", i, minCost);

        ret *= minCost;
    }

    return ret;
}
