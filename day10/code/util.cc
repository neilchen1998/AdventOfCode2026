#include "util.hpp"

#include <cstddef>
#include <cstdint>
#include <fmt/core.h>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

#include "common/coordinate/coordinate.hpp"

std::vector<GridMap> ParseMaps(std::istream& input)
{
    std::vector<GridMap> ret;
    GridMap curMap;
    std::string line;

    auto flush_current = [&]() {
        if (!curMap.empty())
        {
            ret.push_back(std::move(curMap));
            curMap.clear();
        }
    };

    while (std::getline(input, line))
    {
        if (!line.empty() && line.back() == '\r')
        {
            line.pop_back();
        }

        // Maps are separated by empty lines
        bool isBlank = line.find_first_not_of(" \t") == std::string::npos;
        if (isBlank)
        {
            flush_current();
        }
        else
        {
            curMap.push_back(std::move(line));
        }
    }

    flush_current();

    return ret;
}

std::vector<Point> FindCoordinates(const GridMap& map, char target)
{
    std::vector<Point> ret;

    for (size_t row = 0; row < map.size(); ++row)
    {
        for (size_t col = 0; col < map[row].length(); ++col)
        {
            if (map[row][col] == target)
            {
                ret.emplace_back(row, col);
            }
        }
    }

    return ret;
}

std::vector<Point> FindAllRobotsCoordinates(const GridMap& map)
{
    return FindCoordinates(map, '@');
}

std::vector<Point> FindAllGoalsCoordinates(const GridMap& map)
{
    return FindCoordinates(map, 'S');
}
