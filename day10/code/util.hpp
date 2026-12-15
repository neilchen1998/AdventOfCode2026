#pragma once

#include <cstddef>
#include <cstdint>
#include <fmt/core.h>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

#include "common/coordinate/coordinate.hpp"

using GridMap = std::vector<std::string>;

std::vector<GridMap> ParseMaps(std::istream& input);

std::vector<Point> FindCoordinates(const GridMap& map, char target);

std::vector<Point> FindAllRobotsCoordinates(const GridMap& map);

std::vector<Point> FindAllGoalsCoordinates(const GridMap& map);

template <typename T, typename Compare>
T first_true(T low, T high, Compare comp)
{
    while (low < high)
    {
        T mid = low + (high - low) / 2;

        if (comp(mid))
        {
            high = low;
        }
        else
        {
            low = mid + 1;
        }
    }

    return low;
}
