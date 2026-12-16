#include "part2.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <fmt/core.h>
#include <fmt/ranges.h>
#include <iostream>
#include <regex>
#include <string>
#include <utility>
#include <vector>

#include "util.hpp"

namespace
{

struct Instruction
{
    bool isAdd;
    int64_t x;
    bool conditional = false;
    char op = '\0';
    int64_t threshold = 0;
};

///@brief Represents an inclusive range of possible accumulator values.
/// Both lower and upper are inclusive
struct Interval
{
    int64_t lower;
    int64_t upper;
};

using Intervals = std::vector<Interval>;

std::vector<Instruction> CaptureInstructions(std::istream& input)
{
    std::vector<Instruction> ret;

    std::string line;
    while (std::getline(input, line))
    {
        std::smatch match;

        if (!std::regex_match(line, match, pattern))
        {
            continue;
        }

        Instruction cur {};

        cur.isAdd = (match[2] == "+") ? true : false;

        // Determine the constant based on where acc is NOT located
        cur.x = (match[1] == "acc") ? std::stoll(match[3]) : std::stoll(match[1]);

        // Capture the condition
        if (match[4].matched)
        {
            cur.conditional = true;
            cur.op = match[4].str()[0];
            cur.threshold = std::stoll(match[5]);
        }

        ret.push_back(cur);
    }

    return ret;
}

Intervals MergeIntervals(Intervals intervals)
{
    if (intervals.empty())
    {
        return {};
    }

    auto cmp = [](const Interval& a, const Interval& b) { return std::tie(a.lower, a.upper) < std::tie(b.lower, b.upper); };

    // Sort the intervals based on the lower value
    std::sort(intervals.begin(), intervals.end(), cmp);

    Intervals merged;
    merged.push_back(intervals[0]);

    // Loop through each interval one by one and see if it can be merged with the last element of the merged intervals
    for (size_t i = 1; i < intervals.size(); ++i)
    {
        auto& last = merged.back();
        const auto& cur = intervals[i];

        // Check if it can be merged
        // [12, 56] & [57, 80] => can be merged
        // [12, 30] & [57, 80] => can NOT be merged
        if (cur.lower <= last.upper + 1)
        {
            last.upper = std::max(last.upper, cur.upper);
        }
        else
        {
            merged.push_back(cur);
        }
    }

    return merged;
}

void AddInterval(Intervals& result, int64_t lower, int64_t upper)
{
    if (lower <= upper)
    {
        result.push_back({lower, upper});
    }
}

Intervals ReverseInstruction(const Intervals& possible, const Instruction& ins)
{
    Intervals next;

    const int64_t x = ins.x;
    const int64_t threshold = ins.threshold;

    for (const auto& interval : possible)
    {
        const int64_t lower = interval.lower;
        const int64_t upper = interval.upper;

        // Trivial cases: unconditional instruction
        // There is only one possible predecessor
        if (!ins.conditional)
        {
            // We need to revert the instruction
            // x' = x + a => x = x' - a
            // x' = a - x => x = a - x'
            if (ins.isAdd)
            {
                // x' = x + 5 and the result is [45, 52]
                // then before it must be [37, 45]
                AddInterval(next, lower - x, upper - x);
            }
            else
            {
                // x' = 57 - x and the result is [5, 12]
                // then it was [45, 52] before
                // NOTE: we did a subtract operation, therefore we need to flip the minuhend and the subtrahend
                AddInterval(next, x - upper, x - lower);
            }

            continue;
        }

        // Non-trivial cases: when the conditional instruction was skipped
        if (ins.op == '<')
        {
            // x' = x + 23  if x < 15 and the result is [-12, 54]
            // then before it must be [15, 54]
            AddInterval(next, std::max(lower, threshold), upper);
        }
        else
        {
            // x' = x + 23  if x > 15 and the result is [-12, 54]
            // then before it must be [-12, 14]
            AddInterval(next, lower, std::min(upper, threshold));
        }

        // Non-trivial cases: when the conditional instruction was executed
        int64_t prevLo, prevHi;

        if (ins.isAdd)
        {
            // x' = x + a => x = x' - a
            prevLo = lower - x;
            prevHi = upper - x;
        }
        else
        {
            // x' = a - x => x = a - x'
            // NOTE: we did a subtract operation, therefore we need to flip the minuhend and the subtrahend
            prevLo = x - upper;
            prevHi = x - lower;
        }

        // We deal with the original condition here
        // since the interval is inclusive, we need to subtract one from the upper threshold
        // and plus one from the lower bound
        if (ins.op == '<')
        {
            // if x < 12, that means x was less than or equal to 11 in order to execute the insruction
            prevHi = std::min(prevHi, threshold - 1);
        }
        else
        {
            // if x > 13, that means x was greater than or equal to 14 in order to execute the insruction
            prevLo = std::max(prevLo, threshold + 1);
        }

        AddInterval(next, prevLo, prevHi);
    }

    return MergeIntervals(std::move(next));
}
} // namespace

uint64_t SolvePartTwo(std::istream& input)
{
    const auto instructions = CaptureInstructions(input);

    Intervals possibilities = {{2026, 2026}};

    // Process instructions in reverse order.
    for (size_t i = instructions.size(); i-- > 0;)
    {
        possibilities = ReverseInstruction(possibilities, instructions[i]);

        if (possibilities.empty())
        {
            return 0;
        }
    }

    // Count all integer values in the remaining intervals.
    int64_t count = 0;

    for (const auto& interval : possibilities)
    {
        count += (interval.upper - interval.lower + 1);
    }

    return static_cast<uint64_t>(count);
}
