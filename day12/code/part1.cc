#include "part1.hpp"

#include <array>
#include <cstdarg>
#include <cstddef>
#include <cstdint>
#include <fmt/core.h>
#include <fmt/ranges.h>
#include <regex>
#include <string>
#include <unordered_map>

#include "common/coordinate/coordinate.hpp"
#include "util.hpp"

std::array<char, 6> dirSymbols {'-', '|', 'J', 'L', '7', 'F'};

auto start_end_pos = [](char symbol, const GridMap& map) -> std::pair<Point, Point> {
    const size_t midRow = map.size() / 2;
    const size_t midCol = map.front().length() / 2;

    const size_t lastRow = map.size() - 1;
    const size_t lastCol = map.front().length() - 1;

    switch (symbol)
    {
    case '-':
        return {{midRow, 0}, {midRow, lastCol}};

    case '|':
        return {{0, midCol}, {lastRow, midCol}};

    case 'J':
        return {{0, midCol}, {midRow, 0}};

    case 'L':
        return {{0, midCol}, {midRow, lastCol}};

    case '7':
        return {{lastRow, midCol}, {midRow, 0}};

    case 'F':
        return {{lastRow, midCol}, {midRow, lastCol}};
    }

    throw std::invalid_argument("Unknown pipe symbol");
};

Weights CalculateSixWeights(const GridMap& map)
{
    Weights ret {};

    for (size_t i = 0; i < dirSymbols.size(); ++i)
    {
        char dirSymbol = dirSymbols[i];
        auto [start, goal] = start_end_pos(dirSymbol, map);

        uint32_t weight = FindShortestPath(map, start, goal);

        // fmt::println("Weight ({}) {} => {}: {}", dirSymbol, start, goal, weight);

        ret.insert({dirSymbol, weight});
    }

    return ret;
}

uint32_t FindShortestPathInMap(const GridMap& map, const RoomMap& rooms, const Point& start, const Point& goal)
{
    constexpr uint32_t INF = std::numeric_limits<uint32_t>::max();

    if (map.empty() || map.front().empty())
    {
        return INF;
    }

    const size_t R = map.size();
    const size_t C = map.front().size();

    auto inBounds = [R, C](size_t x, size_t y) -> bool { return x < C && y < R; };

    auto isWalkable = [&map](const Point& p) -> bool { return map[p.row][p.col] == '.'; };

    if (!inBounds(start.col, start.row) || !inBounds(goal.col, goal.row) || !isWalkable(start) || !isWalkable(goal))
    {
        return INF;
    }

    if (start == goal)
    {
        return 0;
    }

    std::priority_queue<DijkstraNode, std::vector<DijkstraNode>, std::greater<DijkstraNode>> open;
    std::unordered_map<Point, uint32_t, PointHash> bestCost;

    bestCost[start] = 0;
    open.push({0, start});

    // '-', '|', 'J', 'L', '7', 'F'
    constexpr int dx[8] = {0, -1, 0, 1, -1, 1, -1, 1};
    constexpr int dy[8] = {-1, 0, 1, 0, -1, -1, 1, 1};

    while (!open.empty())
    {
        const DijkstraNode cur = open.top();
        open.pop();

        auto curIt = bestCost.find(cur.pos);
        if (curIt == bestCost.end() || curIt->second != cur.cost)
        {
            continue;
        }

        if (cur.pos == goal)
        {
            return cur.cost;
        }

        for (int i = 0; i < 8; ++i)
        {
            const size_t nx = static_cast<size_t>(static_cast<ptrdiff_t>(cur.pos.col) + dx[i]);
            const size_t ny = static_cast<size_t>(static_cast<ptrdiff_t>(cur.pos.row) + dy[i]);

            if (!inBounds(nx, ny))
            {
                continue;
            }

            const Point next {nx, ny};
            if (!isWalkable(next))
            {
                continue;
            }

            // Optional: block diagonal corner-cutting when both adjacent cardinal cells are blocked
            if (dx[i] != 0 && dy[i] != 0)
            {
                const Point adj1 {nx, cur.pos.row};
                const Point adj2 {cur.pos.col, ny};
                if (!isWalkable(adj1) && !isWalkable(adj2))
                {
                    continue;
                }
            }

            // Get the neighbour map name
            const char nextName = map[next.row][next.col];
            const char curDirSymbol = dirSymbols[i];


            const uint32_t stepCost = rooms.at(nextName).w.at(curDirSymbol) + 1;
            if (cur.cost > INF - stepCost)
            {
                continue;
            }
            const uint32_t nextCost = cur.cost + stepCost;

            auto nextIt = bestCost.find(next);
            if (nextIt != bestCost.end() && nextIt->second <= nextCost)
            {
                continue;
            }

            bestCost[next] = nextCost;
            open.push({nextCost, next});
        }
    }

    return INF;
}

Weights CalculateSixWeightsMap(const GridMap& map)
{
    Weights ret {};
}

uint64_t SolvePartOne(std::istream& input)
{
    uint64_t ret = 0;

    RoomMap rooms = ParseRoomBlueprints(input);

    for (auto& [name, room] : rooms)
    {
        room.w = CalculateSixWeights(room.mundane);

        // fmt::println("Room {}: {}", name, room.mundane);
    }

    return ret;
}
