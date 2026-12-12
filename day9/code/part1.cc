#include "part1.hpp"

#include <Eigen/Dense>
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
#include <sys/types.h>
#include <type_traits>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <variant>
#include <vector>

#include "util.hpp"

uint64_t SolvePartOne(std::istream& input)
{
    std::vector<std::string> puzzle = ParsePuzzle(input);

    const size_t R = puzzle.size();
    const size_t C = puzzle.front().size();

    size_t rowCnt = 0;
    for (const auto& row : puzzle)
    {
        if (row.size() != C)
        {
            throw std::runtime_error(fmt::format("Invalid puzzle dimensions at line {}.", rowCnt));
        }

        ++rowCnt;
    }

    std::vector<std::vector<std::unordered_set<char>>> possibilities(R, std::vector<std::unordered_set<char>>(C));

    // Insert the possibilities based on the element
    for (size_t row = 0; row < R; ++row)
    {
        for (size_t col = 0; col < C; ++col)
        {
            if (puzzle[row][col] == '.')
            {
                for (const auto& [shape, _] : shapes)
                {
                    possibilities[row][col].insert(shape);
                }
            }
        }
    }

    // Constraint propagation
    bool changed = true;
    while (changed)
    {
        changed = false;

        for (size_t row = 0; row < R; ++row)
        {
            for (size_t col = 0; col < C; ++col)
            {
                if (puzzle[row][col] != '.')
                {
                    continue;
                }

                std::unordered_set<char> curValidCandidates;

                // Try all possible shapes of the current element
                for (char candidate : possibilities[row][col])
                {
                    bool candidateIsValid = true;

                    // Check all four directions of the current element
                    for (const char dir : {'U', 'D', 'L', 'R'})
                    {
                        const auto& [dRow, dCol] = moves.at(dir);
                        const int32_t u = static_cast<int32_t>(row) + dRow;
                        const int32_t v = static_cast<int32_t>(col) + dCol;

                        const bool isConnected = shapes.at(candidate).count(dir) > 0;

                        if (u < 0 || u >= R || v < 0 || v >= C)
                        {
                            if (isConnected)
                            {
                                candidateIsValid = false;
                            }

                            continue;
                        }

                        const char neighbour = puzzle[u][v];

                        // If the neighbour is an obstacle, then that invalidate the candidate
                        if (neighbour == '#')
                        {
                            if (isConnected)
                            {
                                candidateIsValid = false;
                            }

                            continue;
                        }

                        // Check if the neighbor has at least one candidate that is compatible with this shape
                        bool hasCompatibleNeighbour = false;

                        const char oppositeDir = opposites.at(dir);

                        if (neighbour == '.')
                        {
                            // The shape of the neighbour is still TBD, hence we need to check for all possible shapes
                            for (char neighbourCandidate : possibilities[u][v])
                            {
                                if (const bool neighbourIsConnected = shapes.at(neighbourCandidate).count(oppositeDir);
                                    isConnected == neighbourIsConnected)
                                {
                                    hasCompatibleNeighbour = true;
                                    break;
                                }
                            }
                        }
                        else
                        {
                            const bool neighbourIsConnected = shapes.at(neighbour).count(oppositeDir);

                            hasCompatibleNeighbour = (isConnected == neighbourIsConnected);
                        }

                        if (!hasCompatibleNeighbour)
                        {
                            candidateIsValid = false;
                            break;
                        }
                    }

                    // Insert a candidate to the set if and only if this candidate is valid
                    if (candidateIsValid)
                    {
                        curValidCandidates.insert(candidate);
                    }
                }

                // Compare with the old possibilities and update them when the candidates have updated
                if (curValidCandidates != possibilities[row][col])
                {
                    possibilities[row][col] = std::move(curValidCandidates);
                    changed = true;
                }
            }
        }

        // Replace tiles whose shape is now determined.
        for (size_t row = 0; row < R; ++row)
        {
            for (size_t col = 0; col < C; ++col)
            {
                if (puzzle[row][col] == '.' && possibilities[row][col].size() == 1)
                {
                    puzzle[row][col] = *possibilities[row][col].cbegin();
                    changed = true;
                }
            }
        }
    }

    // Loop through each element on the puzzle and calculate the final cost
    uint64_t ret = 0;
    for (size_t row = 0; row < R; ++row)
    {
        for (size_t col = 0; col < C; ++col)
        {
            ret += CalculateCost(puzzle[row][col], row, col);
        }
    }

    return ret;
}
