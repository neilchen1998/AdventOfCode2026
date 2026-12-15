#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <istream>

#include "common/coordinate/coordinate.hpp"
#include "util.hpp"

using Positions = std::vector<Point>;
constexpr uint32_t INF = std::numeric_limits<uint32_t>::max();

struct Node
{
    ///@brief  Total estimated cost (f = g + h)
    uint64_t f;

    ///@brief Path cost
    uint32_t g;

    ///@ The positions of all robots
    Positions positions;
};

struct NodeCompare
{
    bool operator()(const Node& lhs, const Node& rhs) const noexcept
    {
        // Check if two nodes share the same value of total estimated cost
        if (lhs.f != rhs.f)
        {
            // Prefer less total cost
            return lhs.f > rhs.f;
        }

        // If two nodes share the same value of total estimated cost,
        // prefer less heuristic cost (higher path cost)
        return lhs.g < rhs.g;
    }
};

using OpenSet = std::priority_queue<Node, std::vector<Node>, NodeCompare>;

struct PositionsHash
{
    size_t operator()(const Positions& positions) const
    {
        size_t seed = 0;

        for (const auto& p : positions)
        {
            size_t h = PointHash {}(p);
            seed ^= h + 0x9e3779b9 + (seed << 6) + (seed >> 2);
        }

        return seed;
    }
};

uint64_t SolvePartTwo(std::istream& input);
