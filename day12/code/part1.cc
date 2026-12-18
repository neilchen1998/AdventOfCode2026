#include "part1.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <cstdint>
#include <iostream>
#include <limits>
#include <queue>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include "util.hpp"

DoorMatrix expandRoomOneLevel(const SolverContext& ctx, int roomId, const std::vector<DoorMatrix>& prevLevelCosts)
{
    const Room& room = ctx.rooms[roomId];
    int rows = static_cast<int>(room.recursive.size());
    int cols = static_cast<int>(room.recursive[0].size());

    int numStates = rows * cols * NUM_PORTS;
    auto stateIdx = [cols](int r, int c, int port) noexcept { return (r * cols + c) * NUM_PORTS + port; };

    struct Node
    {
        uint64_t cost;
        int state;
        bool operator>(const Node& other) const noexcept
        {
            return cost > other.cost;
        }
    };

    constexpr int dr[4] = {-1, 1, 0, 0};
    constexpr int dc[4] = {0, 0, -1, 1};

    auto runFromEntryPort = [&](int startInPort) -> std::array<uint64_t, NUM_PORTS> {
        std::array<uint64_t, NUM_PORTS> outDists {};
        outDists.fill(INF);

        std::vector<uint64_t> dist(numStates, INF);
        std::priority_queue<Node, std::vector<Node>, std::greater<Node>> pq;

        for (auto [sr, sc] : edgeCells(startInPort, rows, cols))
        {
            int sIdx = stateIdx(sr, sc, startInPort);
            if (dist[sIdx] > 0)
            {
                dist[sIdx] = 0;
                pq.push({0, sIdx});
            }
        }

        while (!pq.empty())
        {
            auto [curCost, st] = pq.top();
            pq.pop();

            if (curCost != dist[st])
            {
                continue;
            }

            int enterP = st % NUM_PORTS;
            int cell = st / NUM_PORTS;
            int r = cell / cols;
            int c = cell % cols;

            char sym = room.recursive[r][c];
            auto symIt = ctx.symToId.find(sym);
            if (symIt == ctx.symToId.end())
            {
                continue;
            }
            const DoorMatrix& subCosts = prevLevelCosts[symIt->second];

            for (int exitP = 0; exitP < NUM_PORTS; ++exitP)
            {
                uint64_t w = subCosts[enterP][exitP];
                if (w >= INF || curCost > INF - w)
                {
                    continue;
                }
                uint64_t afterRoom = curCost + w;

                if ((exitP == 0 && r == 0) || (exitP == 1 && r == rows - 1) || (exitP == 2 && c == 0) || (exitP == 3 && c == cols - 1))
                {
                    outDists[exitP] = std::min(outDists[exitP], afterRoom);
                }

                int nr = r + dr[exitP];
                int nc = c + dc[exitP];
                if (nr >= 0 && nr < rows && nc >= 0 && nc < cols && afterRoom < INF - 1)
                {
                    int nextEnterP = oppositePort(exitP);
                    int nextState = stateIdx(nr, nc, nextEnterP);
                    uint64_t nextCost = afterRoom + 1;
                    if (nextCost < dist[nextState])
                    {
                        dist[nextState] = nextCost;
                        pq.push({nextCost, nextState});
                    }
                }
            }
        }

        return outDists;
    };

    DoorMatrix result {};
    for (int inP = 0; inP < NUM_PORTS; ++inP)
    {
        result[inP] = runFromEntryPort(inP);
    }
    return result;
}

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
            nextCosts[r.id] = expandRoomOneLevel(ctx, r.id, levelCosts);
        }
        levelCosts = std::move(nextCosts);
    }

    return levelCosts[ctx.rootId][2][3];
}

uint64_t SolvePartOne(std::istream& input)
{
    return SolveFewestStepsWithExpansions(input, 9);
}
