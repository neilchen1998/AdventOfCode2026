#include "part2.hpp"

#include <cstdarg>
#include <cstddef>
#include <cstdint>
#include <fmt/core.h>
#include <fmt/ranges.h>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

#include "util.hpp"

uint64_t SolvePartTwo(std::istream& input)
{
    CNF cnf;

    std::vector<std::string> puzzle = ParsePuzzle(input);

    const size_t R = puzzle.size();
    const size_t C = puzzle.front().size();

    auto is_within = [&](size_t r, size_t c) -> bool { return r >= 0 && r < R && c >= 0 && c < C; };

    // We need to store the SAT variables
    // There are two groups: horizontal and vertical
    //
    // horizontalEdges[0][0] denotes if (0, 0) is connected to (0, 1)
    // horizontalEdges[0][0] = 0 means that this cell is NOT connected to its horizontal neighbour
    // horizontalEdges[0][0] = 0 means that this cell is connected to its horizontal neighbour
    //
    // horizontalEdges:
    //
    //         c=0       c=1       c=2
    // r=0   [  1   ]  [  2   ]  [  0   ]
    // r=1   [  3   ]  [  4   ]  [  0   ]
    // r=2   [  5   ]  [  6   ]  [  0   ]
    //
    // verticalEdges:
    //
    //         c=0       c=1       c=2
    // r=0   [  1   ]  [  2   ]  [  3   ]
    // r=1   [  4   ]  [  5   ]  [  6   ]
    // r=2   [  0   ]  [  0   ]  [  0   ]
    //
    // NOTE: The value in an element means the variable ID, NOT the number of variables

    std::vector<std::vector<int>> horizontalEdges(R, std::vector<int>(C, 0));
    std::vector<std::vector<int>> verticalEdges(R, std::vector<int>(C, 0));

    for (size_t row = 0; row < R; ++row)
    {
        for (size_t col = 0; col < C; ++col)
        {
            if (col + 1 < C)
            {
                horizontalEdges[row][col] = cnf.newVar();
            }

            if (row + 1 < R)
            {
                verticalEdges[row][col] = cnf.newVar();
            }
        }
    }

    auto get_edge_var = [&](int row, int col, Direction dir) -> int {
        switch (dir)
        {
        case Direction::Up:
        {
            return verticalEdges[row - 1][col];
        }
        case Direction::Right:
        {
            return horizontalEdges[row][col];
        }
        case Direction::Down:
        {
            return verticalEdges[row][col];
        }
        case Direction::Left:
        {
            return horizontalEdges[row][col - 1];
        }
        }
    };

    auto get_tile_dir = [](char title) -> std::string {
        switch (title)
        {
        case '.':
            return "?";
        case '|':
            return "UD";
        case '-':
            return "RL";
        case 'F':
            return "DR";
        case '7':
            return "DL";
        case 'L':
            return "UR";
        case 'J':
            return "UL";
        case '#':
            return "";
        default:
            throw std::runtime_error("Unknown tile");
        }
    };

    auto add_exactly_two_constraints = [&](const std::vector<int>& edges) {

    };

    return {};
}
