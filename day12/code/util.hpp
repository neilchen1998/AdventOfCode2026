#pragma once

#include <cstdint>
#include <iostream>
#include <queue>
#include <string>
#include <unordered_map>
#include <vector>

#include "common/coordinate/coordinate.hpp"

using Weights = std::unordered_map<char, uint16_t>;

struct RoomEntry
{
    std::vector<std::string> recursive;
    std::vector<std::string> mundane;
    Weights w;
};

using RoomMap = std::unordered_map<char, RoomEntry>;

struct DijkstraNode
{
    uint32_t cost;
    Point pos;

    bool operator>(const DijkstraNode& other) const noexcept
    {
        return cost > other.cost;
    }
};

using OpenSet = std::priority_queue<DijkstraNode, std::vector<DijkstraNode>, std::greater<DijkstraNode>>;

RoomMap ParseRoomBlueprints(std::istream& input);
