#pragma once

#include <cstdarg>
#include <cstddef>
#include <cstdint>
#include <fmt/core.h>
#include <fmt/ranges.h>
#include <iostream>
#include <string>
#include <vector>

uint64_t CalculateCost(const char c, const size_t row, const size_t col);

std::vector<std::string> ParsePuzzle(std::istream& input);
