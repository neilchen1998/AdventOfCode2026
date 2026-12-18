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

enum class Port : int
{
    Top = 0,
    Bottom = 1,
    Left = 2,
    Right = 3,
    Count
};

constexpr size_t NUM_PORTS = static_cast<size_t>(Port::Count);

using DoorMatrix = std::array<std::array<uint64_t, NUM_PORTS>, NUM_PORTS>;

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
    std::vector<Room> rooms;
    std::unordered_map<char, int> symToId;
    int rootId = -1;
};

std::vector<Point> edgeCells(int port, int rows, int cols);

///@brief  Parses room definitions from an input stream and returns the populated solver context.
///
/// Each room must contain both a recursive grid and a mundane grid; the room marked
/// 'T' is used as the root.
///
/// @param input The input stream
/// @return A struct of type SolverContext that holds all the rooms
/// @throw std::runtime_error if a room is incomplete or no root room is present
SolverContext ParseRoom(std::istream& input);
