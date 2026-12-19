#pragma once

#include <cstddef>
#include <cstdint>
#include <iostream>
#include <queue>
#include <string>
#include <unordered_map>
#include <vector>

#include "common/coordinate/coordinate.hpp"

constexpr uint64_t INF = std::numeric_limits<uint64_t>::max() / 4;

enum class Edge : int
{
    Top = 0,
    Bottom = 1,
    Left = 2,
    Right = 3,
    Count
};

constexpr size_t NUM_OF_EDGES = static_cast<size_t>(Edge::Count);

using DoorCosts = std::array<uint64_t, NUM_OF_EDGES>;
using DoorMatrix = std::array<DoorCosts, NUM_OF_EDGES>;

struct Room
{
    char symbol = '\0';
    int id = -1;
    std::vector<std::string> recursive;
    std::vector<std::string> mundane;
    DoorMatrix baseCost {};
};

struct SolverContext
{
    ///@brief A vector of all rooms
    std::vector<Room> rooms;

    ///@brief A mapping from each symbol to its corresponding unique room ID
    std::unordered_map<char, int> symbolToID;

    ///@brief The ID of the main start map
    int rootID = -1;
};

std::vector<Point> GetBoundaryCells(Edge edge, int rows, int cols);

///@brief  Parses room definitions from an input stream and returns the populated solver context.
///
/// Each room must contain both a recursive grid and a mundane grid; the room marked
/// 'T' is used as the root.
///
/// @param input The input stream
/// @return A struct of type SolverContext that holds all the rooms
/// @throw std::runtime_error if a room is incomplete or no root room is present
SolverContext ParseRoom(std::istream& input);
