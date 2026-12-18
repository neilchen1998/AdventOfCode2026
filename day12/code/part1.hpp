#pragma once

#include <cstdint>
#include <istream>

#include "common/coordinate/coordinate.hpp"

inline constexpr int oppositePort(int p) noexcept
{
    switch (p)
    {
    case 0:
        return 1;
    case 1:
        return 0;
    case 2:
        return 3;
    case 3:
        return 2;
    default:
        return -1;
    }
}

uint64_t SolvePartOne(std::istream& input);
