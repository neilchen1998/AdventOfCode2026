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
#include <limits>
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

struct Description
{
    const InstructionSet* instruction = nullptr;
    size_t unresolvedUpstreamCnt = 0;
    bool visited = false;
};

struct Node
{
    ///@brief The IDs of descriptions that define this node
    std::vector<size_t> descriptions;

    ///@brief The IDs of nodes that are dependent on this node
    std::vector<size_t> downstreams;

    ///@brief An optional member of Point if solved
    std::optional<Point> pt = std::nullopt;
};

Point SolvePartOne(std::istream& input)
{
    constexpr std::string TARGET {"SHOVEL"};
    std::vector<InstructionSet> instructions = GetInstructions(input);

    // We need to use fmt::join since we are using std::views::take() to slice up std::vector<InstructionSet>
    // fmt::println("Print first five instructions: \n{}", fmt::join(instructions | std::views::transform(format_instruction) | std::views::take(5),
    // "\n"));

    // Process all the instructions to generate a graph and a vector of descriptions
    std::unordered_map<std::string, Node> graph;
    std::vector<Description> descriptions;

    for (const auto& instr : instructions)
    {
        std::visit(
            [&](const auto& arg) {
                // Insert the node name to the graph
                auto [it, inserted] = graph.try_emplace(arg.node);
                if (!inserted)
                {
                    return;
                }

                const size_t idx = descriptions.size();
                it->second.descriptions.push_back(idx);
                descriptions.emplace_back(&instr);
            },
            instr);
    }

    // Gather all upstream nodes that can help us find the target
    std::unordered_set<std::string> upstreamNodes;
    std::queue<std::string> q;
    q.emplace(TARGET); // q.push(TARGET) does NOT work since TARGET is of type std::string_view

    while (!q.empty())
    {
        std::string cur = std::move(q.front());
        q.pop();

        if (auto p = upstreamNodes.insert(cur); p.second != true)
        {
            continue;
        }

        // Make sure the node is present in the graph
        const auto it = graph.find(cur);
        if (it == graph.end())
        {
            throw std::runtime_error("Undefined location: " + cur);
        }

        // Process all the descriptions that this node carries
        // add the nodes that mentions the current node to the queue
        for (const size_t idx : it->second.descriptions)
        {
            // clang-format off
            std::visit(
            [&](auto&& instr)
            {
                using T = std::decay_t<decltype(instr)>;

                // We only care about RelativeInstruction & BetweenInstruction
                // since PointInstruction is trivial
                if constexpr (std::is_same_v<T, RelativeInstruction>)
                {
                    q.push(instr.ref);
                }
                else if constexpr (std::is_same_v<T, BetweenInstruction>)
                {
                    q.push(instr.ref1);
                    q.push(instr.ref2);
                }
            }, *descriptions[idx].instruction);
            // clang-format on
        }
    }

    // Build the relationship map from all the upstream nodes
    for (const std::string& node : upstreamNodes)
    {
        for (const size_t idx : graph.at(node).descriptions)
        {
            auto add_dependency = [&](const std::string& dep) mutable {
                ++descriptions[idx].unresolvedUpstreamCnt;

                graph.at(dep).downstreams.push_back(idx);
            };

            // clang-format off
            std::visit(
            [&](auto&& instr)
            {
                using T = std::decay_t<decltype(instr)>;

                // We only care about RelativeInstruction & BetweenInstruction
                // since PointInstruction is trivial
                if constexpr (std::is_same_v<T, RelativeInstruction>)
                {
                    add_dependency(instr.ref);
                }
                else if constexpr (std::is_same_v<T, BetweenInstruction>)
                {
                    add_dependency(instr.ref1);
                    add_dependency(instr.ref2);
                }
            }, *descriptions[idx].instruction);
            // clang-format on
        }
    }

    // Topological sort (Kahn's algorithm)
    // Use a queue to store the IDs of nodes to visit
    // Explore nodes without no resolved upstream nodes
    std::queue<size_t> qDescription;
    for (const std::string& node : upstreamNodes)
    {
        for (const size_t idx : graph.at(node).descriptions)
        {
            if (descriptions[idx].unresolvedUpstreamCnt == 0)
            {
                qDescription.push(idx);
                // fmt::println("Node: {}", node);
            }
        }
    }

    while (!qDescription.empty())
    {
        const size_t descriptionIdx = qDescription.front();
        qDescription.pop();

        Description* curDescriptionPtr = &descriptions[descriptionIdx];

        if (curDescriptionPtr->visited)
        {
            continue;
        }

        curDescriptionPtr->visited = true;

        // clang-format off
        const Point result = std::visit([&](const auto& instr) -> Point
        {
            using T = std::decay_t<decltype(instr)>;

            if constexpr (std::is_same_v<T, PointInstruction>)
            {
                return { instr.x, instr.y };
            }
            else if constexpr (std::is_same_v<T, RelativeInstruction>)
            {
                const Point& ref = *graph.at(instr.ref).pt;

                return {ref.x + instr.dx, ref.y + instr.dy};
            }
            else if constexpr (std::is_same_v<T, BetweenInstruction>)
            {
                const Point& ref1 = *graph.at(instr.ref1).pt;
                const Point& ref2 = *graph.at(instr.ref2).pt;

                return {static_cast<int32_t>(0.5 * (ref1.x + ref2.x)), static_cast<int32_t>(0.5 * (ref1.y + ref2.y))};
            }
            else
            {
                static_assert(std::is_same_v<T, void>, "Unhandled instruction type");
            }
        }, *curDescriptionPtr->instruction);
        // clang-format on

        // Find the destination node of what this instruction takes us to
        const std::string& destinationNodeName =
            std::visit([](const auto& instr) -> const std::string& { return instr.node; }, *curDescriptionPtr->instruction);

        // Check if the node from the graph has been solved already
        // if not, then update it
        // if so, then check if the current instruction yields the same result as the previous one does
        Node& node = graph.at(destinationNodeName);
        if (!node.pt)
        {
            node.pt = result;
        }
        else if (*node.pt != result)
        {
            throw std::runtime_error(fmt::format("Conflicting coordinates for {}: {} vs {}", destinationNodeName, *node.pt, result));
        }

        // Loop through all the downstream nodes of the destination node
        for (const size_t downstreamIdx : node.downstreams)
        {
            --descriptions[downstreamIdx].unresolvedUpstreamCnt;

            // Only add to the queue for exploration when there is no unresolved nodes anymore
            if (descriptions[downstreamIdx].unresolvedUpstreamCnt == 0)
            {
                qDescription.push(downstreamIdx);
            }
        }
    }

    const auto& result = graph.at(TARGET).pt;

    if (!result)
    {
        throw std::runtime_error("SHOVEL could not be calculated");
    }

    return *result;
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
