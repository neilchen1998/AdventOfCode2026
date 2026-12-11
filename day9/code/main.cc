#include <Eigen/Dense>
#include <algorithm>
#include <array>
#include <cassert>
#include <compare>
#include <cstdarg>
#include <cstddef>
#include <cstdint>
#include <filesystem>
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

#include "common/io/io.hpp"
#include "common/test/test.hpp"

const std::unordered_map<char, std::unordered_set<char>> shapes {{'|', {'U', 'D'}}, {'-', {'L', 'R'}}, {'F', {'D', 'R'}},
                                                                 {'7', {'D', 'L'}}, {'L', {'U', 'R'}}, {'J', {'U', 'L'}}};

const std::unordered_map<char, std::pair<int, int>> moves = {{'U', {-1, 0}}, {'D', {1, 0}}, {'L', {0, -1}}, {'R', {0, 1}}};

const std::unordered_map<char, char> opposites = {{'U', 'D'}, {'D', 'U'}, {'L', 'R'}, {'R', 'L'}};

uint64_t CalculateCost(const char c, const size_t row, const size_t col)
{
    uint64_t baseCost = 0;

    switch (c)
    {
    case '|':
        baseCost = 2;
        break;
    case '-':
        baseCost = 3;
        break;
    case 'F':
        baseCost = 5;
        break;
    case '7':
        baseCost = 7;
        break;
    case 'L':
        baseCost = 11;
        break;
    case 'J':
        baseCost = 13;
        break;
    default:
        break;
    }

    return baseCost * (1 + row + 1000 * col);
}

std::vector<std::string> ParsePuzzle(std::istream& input)
{
    std::vector<std::string> ret;

    std::string line;
    while (std::getline(input, line))
    {
        if (line.empty())
        {
            continue;
        }

        ret.push_back(std::move(line));
    }

    if (input.bad())
    {
        throw std::runtime_error("An I/O error occurred while reading the file.");
    }

    return ret;
}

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
                                if (const bool neighbourIsConnected = shapes.at(neighbourCandidate).count(oppositeDir); isConnected == neighbourIsConnected)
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

int main()
{
    const std::filesystem::path filePath = "day9/input/day09.txt";
    std::ifstream file {filePath};

    if (!file)
    {
        fmt::println(stderr, "Error: Could not open '{}'\n", filePath.string());
        return 1;
    }

    // clang-format off
    std::vector<std::string> testInputs
    {
        "..........",
        ".|.F..|...",
        "..|....-..",
        "...L.F-..J",
        "L...#...-.",
        ".....-...|",
        "..7#L..|..",
        "|.........",
        "..||..-.-.",
        "..........",
    };
    // clang-format on

    std::istringstream testCase(JoinLines(testInputs));

    {
        TEST_EQ(SolvePartOne(testCase), 1853455, "Part One Test case #{}", 1);

        fmt::println("Ans one: {}", SolvePartOne(file));
    }

    file.clear();  // clears EOF state
    file.seekg(0); // returns to start of file

    testCase.clear();  // clears EOF state
    testCase.seekg(0); // returns to start of file

    return 0;
}
