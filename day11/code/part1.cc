#include "part1.hpp"

#include <cstdarg>
#include <cstddef>
#include <cstdint>
#include <fmt/core.h>
#include <fmt/ranges.h>
#include <regex>
#include <string>

#include "common/coordinate/coordinate.hpp"
#include "util.hpp"

int64_t SolvePartOne(std::istream& input)
{
    int64_t ret = 2026;

    std::string line;

    auto apply_op = [](int64_t lhs, int64_t rhs, const std::string& op) -> int64_t {
        if (op == "+")
        {
            return lhs + rhs;
        }
        else
        {
            return lhs - rhs;
        }
    };

    auto if_true = [](int64_t lhs, int64_t rhs, const std::string& op) -> bool {
        if (op == ">" && lhs > rhs)
        {
            return true;
        }
        else if (op == "<" && lhs < rhs)
        {
            return true;
        }

        return false;
    };

    while (std::getline(input, line))
    {
        std::smatch match;

        if (!std::regex_match(line, match, pattern))
        {
            continue;
        }

        const std::string op = match[2];

        // Check the optional condition first
        if (match[4].matched)
        {
            int64_t conditionValue = std::stoll(match[5]);

            if (!if_true(ret, conditionValue, match[4]))
            {
                continue;
            }
        }

        // Capture the LHS & RHS values by finding where acc is located
        int64_t lhs = (match[1] == "acc") ? ret : std::stoll(match[1]);
        int64_t rhs = (match[3] == "acc") ? ret : std::stoll(match[3]);

        ret = apply_op(lhs, rhs, op);
    }

    return ret;
}
