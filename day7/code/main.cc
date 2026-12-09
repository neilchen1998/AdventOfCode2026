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
#include <numeric>
#include <optional>
#include <queue>
#include <ranges>
#include <regex>
#include <sstream>
#include <string>
#include <string_view>
#include <type_traits>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <variant>
#include <vector>

#include "common/io/io.hpp"
#include "common/test/test.hpp"

struct Point
{
    int32_t x {};
    int32_t y {};

    [[nodiscard]]
    Point operator+(const Point& other) const noexcept
    {
        return {x + other.x, y + other.y};
    }

    [[nodiscard]]
    Point operator-(const Point& other) const noexcept
    {
        return {x - other.x, y - other.y};
    }

    bool operator==(const Point&) const = default;
};

template <>
struct fmt::formatter<Point> : fmt::formatter<std::string>
{
    auto format(const Point& p, fmt::format_context& ctx) const
    {
        return fmt::format_to(ctx.out(), "({}, {})", p.x, p.y);
    }
};

struct PointInstruction
{
    std::string node;
    int32_t x;
    int32_t y;
};

struct RelativeInstruction
{
    std::string node;
    std::string ref;
    int32_t dx;
    int32_t dy;
};

struct BetweenInstruction
{
    std::string node;
    std::string ref1;
    std::string ref2;
};

auto format_as(const BetweenInstruction& op)
{
    return fmt::format("{} is between {} and {}", op.node, op.ref1, op.ref2);
}

using InstructionSet = std::variant<PointInstruction, RelativeInstruction, BetweenInstruction>;

auto format_instruction(const InstructionSet& instruction)
{
    // clang-format off
    return std::visit([](auto&& instruction)
    {
        using T = std::decay_t<decltype(instruction)>;

        if constexpr (std::is_same_v<T, PointInstruction>)
        {
            return fmt::format("{} is at {},{}", instruction.node, instruction.x, instruction.y);
        }
        else if constexpr (std::is_same_v<T, RelativeInstruction>)
        {
            // NOTE: {:+} always shows the sign of a number
            return fmt::format("{} is {:+}, {:+} from {}", instruction.node, instruction.dx, instruction.dy, instruction.ref);
        }
        else if constexpr (std::is_same_v<T, BetweenInstruction>)
        {
            return fmt::format("{} is between {} and {}", instruction.node, instruction.ref1, instruction.ref2);
        }
        else
        {
            // We have exhausted all the types
            static_assert(false, "non-exhaustive visitor!");
        }
    }, instruction);
    // clang-format on
}

std::vector<InstructionSet> GetInstructions(std::istream& input)
{
    std::vector<InstructionSet> ret;

    // ABC is at 10606,13707
    const std::regex absoluteRegex(R"((\w+) is at (-?\d+),(-?\d+))");

    // BCD is +17,-161 from ABC
    // BCD is -17,+161 from ABC
    const std::regex relativeRegex(R"((\w+) is ([+-]?\d+),([+-]?\d+) from (\w+))");

    // SHOVEL is between FGH and CDE
    // XYZ is between FGH and CDE
    const std::regex betweenRegex(R"((\w+) is between (\w+) and (\w+))");

    std::string line;

    while (std::getline(input, line))
    {
        std::smatch match;

        if (std::regex_match(line, match, absoluteRegex))
        {
            PointInstruction op {match[1].str(), std::stoi(match[2]), std::stoi(match[3])};
            ret.push_back(op);
            // fmt::println("{}", op);
        }
        else if (std::regex_match(line, match, relativeRegex))
        {
            RelativeInstruction op {match[1].str(), match[4].str(), std::stoi(match[2]), std::stoi(match[3])};
            ret.push_back(op);
            // fmt::println("{}", op);
        }
        else if (std::regex_match(line, match, betweenRegex))
        {
            BetweenInstruction op {match[1].str(), match[2].str(), match[3].str()};
            ret.push_back(op);
            // fmt::println("{}", op);
        }
    }

    if (input.bad())
    {
        throw std::runtime_error("An I/O error occurred while reading the file.");
    }

    return ret;
}

Point SolvePartOne(std::istream& input)
{
    std::vector<InstructionSet> instructions = GetInstructions(input);

    // We need to use fmt::join since we are using std::views::take() to slice up std::vector<InstructionSet>
    // fmt::println("Print first five instructions: \n{}", fmt::join(instructions | std::views::transform(format_instruction) | std::views::take(5), "\n"));
    //
    //
    std::unordered_map<std::string, Point> pts;
    for (const auto& instruction : instructions)
    {
        if (const auto* pval = std::get_if<PointInstruction>(&instruction))
        {
            pts[pval->node] = Point {pval->x, pval->y};
        }
    }

    return Point {0, 0};
}

// Point SolvePartTwo(std::istream& input)
// {
//
// }

int main()
{
    const std::filesystem::path input_path = "day7/input/day07.txt";
    std::ifstream file {input_path};

    if (!file)
    {
        fmt::println(stderr, "Error: Could not open '{}'\n", input_path.string());
        return 1;
    }

    std::vector<std::string> testInputs {"A is at 10606,13707", "B is +17,-161 from A",      "C is -91,+60 from D", "E is at 10379,13888",
                                         "G is +0,-0 from H",   "SHOVEL is between F and C", "F is at 9960,13817",  "D is between E and B"};

    std::istringstream testCase(JoinLines(testInputs));

    {
        TEST_EQ(SolvePartOne(testCase), (Point {12, 22}), "Part One Test case #{}", 1);

        fmt::println("Ans one: {}", SolvePartOne(file));
    }

    file.clear();  // clears EOF state
    file.seekg(0); // returns to start of file

    testCase.clear();  // clears EOF state
    testCase.seekg(0); // returns to start of file

    //     {
    //         const std::array<Point, 3> testKnowns {{{11, 20}, {10, 22}, {12, 20}}};
    //         // TEST_EQ(SolvePartTwo(testCase, testKnowns, 7), (Point {12, 22}), "Part Two Test case #{}", 1);
    //
    //         const std::array<Point, 3> knowns {{{47, 30}, {29, 59}, {56, 35}}};
    //
    //         fmt::println("Ans two: {}", SolvePartTwo(file, knowns));
    //     }

    return 0;
}
