#include <algorithm>
#include <cassert>
#include <cstdarg>
#include <cstddef>
#include <cstdint>
#include <fmt/core.h>
#include <fmt/ranges.h>
#include <iostream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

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
