#pragma once

#include <cassert>
#include <cstddef>
#include <cstdint>
#include <istream>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

const std::unordered_map<char, std::unordered_set<char>> shapes {{'|', {'U', 'D'}}, {'-', {'L', 'R'}}, {'F', {'D', 'R'}},
                                                                 {'7', {'D', 'L'}}, {'L', {'U', 'R'}}, {'J', {'U', 'L'}}};

const std::unordered_map<char, std::pair<int, int>> moves = {{'U', {-1, 0}}, {'D', {1, 0}}, {'L', {0, -1}}, {'R', {0, 1}}};

const std::unordered_map<char, char> opposites = {{'U', 'D'}, {'D', 'U'}, {'L', 'R'}, {'R', 'L'}};

uint64_t CalculateCost(const char c, const size_t row, const size_t col);

std::vector<std::string> ParsePuzzle(std::istream& input);

uint64_t SolvePartOne(std::istream& input);
