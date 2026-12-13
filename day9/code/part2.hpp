#pragma once

#include <array>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <fmt/core.h>
#include <fmt/ostream.h>
#include <fmt/ranges.h>
#include <istream>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

using Coordinate = std::pair<int, int>;
using ConnectedComponents = std::vector<std::vector<int>>;
using Puzzle = std::vector<std::string>;

enum class Direction
{
    Up,
    Left,
    Down,
    Right,
};

constexpr std::array<std::pair<int, int>, 4> directionOffsets = {{
    {-1, 0}, // Up
    {0, -1}, // Left
    {1, 0},  // Down
    {0, 1},  // Right
}};

struct AdjacentVertex
{
    ///@brief The ID of its neighbour
    int vertex;

    ///@brief The SAT variable ID represents the connection between itself and its neighbour
    int edge;
};

struct CNF
{
    int vars = 0;
    std::vector<std::vector<int>> clauses;

    int newVar()
    {
        return ++vars;
    }

    void add(std::vector<int> c)
    {
        clauses.push_back(std::move(c));
    }

    void write(std::ostream& out) const
    {
        fmt::print(out, "p cnf {} {}\n", vars, clauses.size());

        for (const auto& clause : clauses)
        {
            for (int literal : clause)
            {
                fmt::print(out, "{} ", literal);
            }

            fmt::print(out, "0\n");
        }
    }
};

struct SATResult
{
    bool satisfiable = false;
    std::vector<bool> model;
};

uint64_t SolvePartTwo(std::istream& input);
