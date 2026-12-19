#include "part1.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <cstdint>
#include <iostream>
#include <limits>
#include <queue>
#include <tuple>
#include <unordered_map>
#include <utility>
#include <vector>

#include "util.hpp"

namespace
{
/// @brief Finds the opposite edge of the map
///
/// (Top = 0, Bottom = 1, Left = 2, Right = 3)
/// @param edge The input edge
/// @return The opposite edge
constexpr Edge FindOppositeEdge(Edge edge) noexcept
{
    switch (edge)
    {
    case Edge::Top:
        return Edge::Bottom;
    case Edge::Bottom:
        return Edge::Top;
    case Edge::Left:
        return Edge::Right;
    case Edge::Right:
        return Edge::Left;
    default:
        return Edge::Count;
    }
}
} // namespace

///@brief Computes the minimum costs of traveling between every pair of room boundaries
///
///@param ctx Solver context containing room definitions and symbol mappings
///@param roomID ID of the room to expand
///@param prevLevelCosts ID of the room to expand
///@return A door cost matrix where ret[entry][exit] represents the minimum cost of entering the room through entry and leaving through exit
DoorMatrix ExpandRoomOneLevel(const SolverContext& ctx, int roomID, const std::vector<DoorMatrix>& prevLevelCosts)
{
    const Room& room = ctx.rooms[roomID];
    const int R = room.recursive.size();
    const int C = room.recursive.front().size();

    const int NUM_OF_STATES = R * C * NUM_OF_EDGES;

    // A lambda function that encodes the current state to its state ID
    auto encode_state = [C](int row, int col, int edge) noexcept -> int16_t { return (row * C + col) * NUM_OF_EDGES + edge; };

    // A lambda function that decodes the state ID to its state
    auto decode_state = [C](int16_t curState) noexcept -> std::tuple<int, int, int> {
        div_t result = std::div(curState, NUM_OF_EDGES);
        int entry = result.rem;
        int r = result.quot / C;
        int c = result.quot % C;

        return std::tuple {r, c, entry};
    };

    struct Node
    {
        uint64_t cost;
        int stateID;

        auto operator<=>(const Node&) const = default;
    };

    constexpr int dr[4] = {-1, 1, 0, 0};
    constexpr int dc[4] = {0, 0, -1, 1};

    auto RunFromEntry = [&](int start) -> DoorCosts {
        DoorCosts ret {};
        ret.fill(INF);

        std::vector<uint64_t> costs(NUM_OF_STATES, INF);
        std::priority_queue<Node, std::vector<Node>, std::greater<Node>> pq;

        for (auto [sr, sc] : GetBoundaryCells(static_cast<Edge>(start), R, C))
        {
            int sIdx = encode_state(sr, sc, start);
            if (costs[sIdx] > 0)
            {
                costs[sIdx] = 0;
                pq.push({0, sIdx});
            }
        }

        // Use Dijsktra algorithm to find the lowest cost for every door pairs
        while (!pq.empty())
        {
            auto [curCost, curState] = pq.top();
            pq.pop();

            if (curCost != costs[curState])
            {
                continue;
            }

            auto [row, col, entry] = decode_state(curState);

            char symbol = room.recursive[row][col];
            auto it = ctx.symbolToID.find(symbol);
            if (it == ctx.symbolToID.end())
            {
                continue;
            }
            const DoorMatrix& subCosts = prevLevelCosts[it->second];

            for (int exit = 0; exit < NUM_OF_EDGES; ++exit)
            {
                uint64_t w = subCosts[entry][exit];

                // Check if we can lower the cost
                if (w >= INF || curCost > INF - w)
                {
                    continue;
                }

                uint64_t nextRoomCost = curCost + w;

                // We only update the return cost if and only if we reach to the exit at the desired edge
                if ((exit == std::to_underlying(Edge::Top) && row == 0) || (exit == std::to_underlying(Edge::Bottom) && row == R - 1) ||
                    (exit == std::to_underlying(Edge::Left) && col == 0) || (exit == std::to_underlying(Edge::Right) && col == C - 1))
                {
                    ret[exit] = std::min(ret[exit], nextRoomCost);
                    continue;
                }

                // Keep exploring the map
                int nextRow = row + dr[exit];
                int nextCol = col + dc[exit];
                uint64_t nextCost = nextRoomCost + 1;
                if (nextRow < 0 || nextRow >= R || nextCol < 0 || nextCol >= C || nextCost >= INF)
                {
                    continue;
                }

                int nextEntry = static_cast<int>(FindOppositeEdge(static_cast<Edge>(exit)));
                int nextState = encode_state(nextRow, nextCol, nextEntry);
                if (nextCost < costs[nextState])
                {
                    costs[nextState] = nextCost;
                    pq.push({nextCost, nextState});
                }
            }
        }

        return ret;
    };

    DoorMatrix ret {};
    for (int i = 0; i < NUM_OF_EDGES; ++i)
    {
        ret[i] = RunFromEntry(i);
    }

    return ret;
}

///@brief Computes the minimum number of steps required to traverse
/// the recursively expanded main room  from its left edge to right edge.
///
///@param input Input stream containing the room definitions
///@param recursiveExpansions Number of recursive expansion levels to perform
///@return Minimum traversal cost from the left edge to the right edge of the fully expanded root room
uint64_t SolveFewestStepsWithExpansions(std::istream& input, int recursiveExpansions)
{
    SolverContext ctx = ParseRoom(input);

    std::vector<DoorMatrix> levelCosts(ctx.rooms.size());
    for (const auto& r : ctx.rooms)
    {
        levelCosts[r.id] = r.baseCost;
    }

    for (int step = 0; step < recursiveExpansions; ++step)
    {
        std::vector<DoorMatrix> nextCosts(ctx.rooms.size());
        for (const auto& r : ctx.rooms)
        {
            nextCosts[r.id] = ExpandRoomOneLevel(ctx, r.id, levelCosts);
        }
        levelCosts = std::move(nextCosts);
    }

    return levelCosts[ctx.rootID][std::to_underlying(Edge::Left)][std::to_underlying(Edge::Right)];
}

uint64_t SolvePartOne(std::istream& input)
{
    return SolveFewestStepsWithExpansions(input, 9);
}
