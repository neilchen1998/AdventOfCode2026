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
#include <stdexcept>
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

struct AbsolutePointRule
{
    std::string node;
    int32_t x;
    int32_t y;
};

struct RelativePointRule
{
    std::string node;
    std::string ref;
    int32_t dx;
    int32_t dy;
};

struct MidPointRule
{
    std::string node;
    std::string ref1;
    std::string ref2;
};

auto format_as(const MidPointRule& op)
{
    return fmt::format("{} is between {} and {}", op.node, op.ref1, op.ref2);
}

using PlacementRule = std::variant<AbsolutePointRule, RelativePointRule, MidPointRule>;

auto format_rule(const PlacementRule& rule)
{
    // clang-format off
    return std::visit([](auto&& rule)
    {
        using T = std::decay_t<decltype(rule)>;

        if constexpr (std::is_same_v<T, AbsolutePointRule>)
        {
            return fmt::format("{} is at {},{}", rule.node, rule.x, rule.y);
        }
        else if constexpr (std::is_same_v<T, RelativePointRule>)
        {
            // NOTE: {:+} always shows the sign of a number
            return fmt::format("{} is {:+}, {:+} from {}", rule.node, rule.dx, rule.dy, rule.ref);
        }
        else if constexpr (std::is_same_v<T, MidPointRule>)
        {
            return fmt::format("{} is between {} and {}", rule.node, rule.ref1, rule.ref2);
        }
        else
        {
            // We have exhausted all the types
            static_assert(false, "non-exhaustive visitor!");
        }
    }, rule);
    // clang-format on
}

std::vector<PlacementRule> ParseRules(std::istream& input)
{
    std::vector<PlacementRule> ret;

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
            AbsolutePointRule op {match[1].str(), std::stoi(match[2]), std::stoi(match[3])};
            ret.push_back(op);
            // fmt::println("{}", op);
        }
        else if (std::regex_match(line, match, relativeRegex))
        {
            RelativePointRule op {match[1].str(), match[4].str(), std::stoi(match[2]), std::stoi(match[3])};
            ret.push_back(op);
            // fmt::println("{}", op);
        }
        else if (std::regex_match(line, match, betweenRegex))
        {
            MidPointRule op {match[1].str(), match[2].str(), match[3].str()};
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

struct RuleState
{
    const PlacementRule* rule = nullptr;
    size_t unresolvedUpstreamCnt = 0;
    bool visited = false;
};

struct PointNode
{
    ///@brief The IDs of ruleStates that define this node
    std::vector<size_t> ruleStates;

    ///@brief The IDs of nodes that are dependent on this node
    std::vector<size_t> downstreams;

    ///@brief An optional member of Point if solved
    std::optional<Point> pt = std::nullopt;
};

Point SolvePartOne(std::istream& input)
{
    constexpr std::string TARGET {"SHOVEL"};
    std::vector<PlacementRule> rules = ParseRules(input);

    // We need to use fmt::join since we are using std::views::take() to slice up std::vector<PlacementRule>
    // fmt::println("Print first five rules: \n{}", fmt::join(rules | std::views::transform(format_rule) | std::views::take(5), "\n"));

    // Process all the rules to generate a graph and a vector of RuleStates
    std::unordered_map<std::string, PointNode> graph;
    std::vector<RuleState> ruleStates;

    for (const auto& rule : rules)
    {
        // clang-format off
        std::visit([&](const auto& arg)
        {
            // Insert the node name to the graph
            auto [it, _] = graph.try_emplace(arg.node);

            const size_t idx = ruleStates.size();
            it->second.ruleStates.push_back(idx);
            ruleStates.emplace_back(&rule);
        }, rule);
        // clang-format on
    }

    // Gather all upstream nodes that can help us find the target
    std::unordered_set<std::string> upstreamNodes;
    std::queue<std::string> q;
    q.push(TARGET);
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

        // Process all the ruleStates that this node carries
        // add the nodes that mentions the current node to the queue
        for (const size_t idx : it->second.ruleStates)
        {
            // clang-format off
            std::visit(
            [&](auto&& instr)
            {
                using T = std::decay_t<decltype(instr)>;

                // We only care about RelativePointRule & MidPointRule
                // since AbsolutePointRule is trivial
                if constexpr (std::is_same_v<T, RelativePointRule>)
                {
                    q.push(instr.ref);
                }
                else if constexpr (std::is_same_v<T, MidPointRule>)
                {
                    q.push(instr.ref1);
                    q.push(instr.ref2);
                }
            }, *ruleStates[idx].rule);
            // clang-format on
        }
    }

    // Build the relationship map from all the upstream nodes
    for (const std::string& node : upstreamNodes)
    {
        for (const size_t idx : graph.at(node).ruleStates)
        {
            auto add_dependency = [&](const std::string& dep) mutable {
                ++ruleStates[idx].unresolvedUpstreamCnt;

                graph.at(dep).downstreams.push_back(idx);
            };

            // clang-format off
            std::visit(
            [&](auto&& instr)
            {
                using T = std::decay_t<decltype(instr)>;

                // We only care about RelativePointRule & MidPointRule
                // since AbsolutePointRule is trivial
                if constexpr (std::is_same_v<T, RelativePointRule>)
                {
                    add_dependency(instr.ref);
                }
                else if constexpr (std::is_same_v<T, MidPointRule>)
                {
                    add_dependency(instr.ref1);
                    add_dependency(instr.ref2);
                }
            }, *ruleStates[idx].rule);
            // clang-format on
        }
    }

    // fmt::println("Upstream nodes of SHOVEL: {}", upstreamNodes);

    // Topological sort (Kahn's algorithm)
    // Use a queue to store the IDs of nodes to visit
    // Explore nodes without no resolved upstream nodes
    std::queue<size_t> qReadyToExplore;
    for (const std::string& node : upstreamNodes)
    {
        for (const size_t idx : graph.at(node).ruleStates)
        {
            if (ruleStates[idx].unresolvedUpstreamCnt == 0)
            {
                qReadyToExplore.push(idx);
                // fmt::println("PointNode: {}", node);
            }
        }
    }

    while (!qReadyToExplore.empty())
    {
        const size_t descriptionIdx = qReadyToExplore.front();
        qReadyToExplore.pop();

        RuleState* curDescriptionPtr = &ruleStates[descriptionIdx];

        if (curDescriptionPtr->visited)
        {
            continue;
        }

        curDescriptionPtr->visited = true;

        // clang-format off
        const Point result = std::visit([&](const auto& instr) -> Point
        {
            using T = std::decay_t<decltype(instr)>;

            if constexpr (std::is_same_v<T, AbsolutePointRule>)
            {
                return { instr.x, instr.y };
            }
            else if constexpr (std::is_same_v<T, RelativePointRule>)
            {
                const Point& ref = *graph.at(instr.ref).pt;

                return {ref.x + instr.dx, ref.y + instr.dy};
            }
            else if constexpr (std::is_same_v<T, MidPointRule>)
            {
                const Point& ref1 = *graph.at(instr.ref1).pt;
                const Point& ref2 = *graph.at(instr.ref2).pt;

                return {static_cast<int32_t>(0.5 * (ref1.x + ref2.x)), static_cast<int32_t>(0.5 * (ref1.y + ref2.y))};
            }
            else
            {
                static_assert(std::is_same_v<T, void>, "Unhandled rule type");
            }
        }, *curDescriptionPtr->rule);
        // clang-format on

        // Find the destination node of what this rule takes us to
        const std::string& destinationNodeName =
            std::visit([](const auto& target) -> const std::string& { return target.node; }, *curDescriptionPtr->rule);

        // Check if the node from the graph has been solved already
        // if not, then update it
        // if so, then check if the current rule yields the same result as the previous one does
        PointNode& node = graph.at(destinationNodeName);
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
            --ruleStates[downstreamIdx].unresolvedUpstreamCnt;

            // Only add to the queue for exploration when there is no unresolved nodes anymore
            if (ruleStates[downstreamIdx].unresolvedUpstreamCnt == 0)
            {
                qReadyToExplore.push(downstreamIdx);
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

/// Solves a system of linear placement constraints and returns the position
/// of the requested target node.
///
/// @param rules The vector of placement rules
/// @param target The name of the target
/// @return The determined point of the target
Point SolveLinearSystem(const std::vector<PlacementRule>& rules, const std::string& target)
{
    std::unordered_map<std::string, Eigen::Index> name2Column;

    auto get_column = [&name2Column](const std::string& name) -> Eigen::Index {
        auto [it, _] = name2Column.try_emplace(name, name2Column.size());
        return it->second;
    };

    for (const PlacementRule& rule : rules)
    {
        // clang-format off
        std::visit(
        [&](const auto& r)
        {
            using T = std::decay_t<decltype(r)>;

            get_column(r.node);

            if constexpr (std::is_same_v<T, RelativePointRule>)
            {
                get_column(r.ref);
            }
            else if constexpr (std::is_same_v<T, MidPointRule>)
            {
                get_column(r.ref1);
                get_column(r.ref2);
            }
        }, rule);
        // clang-format on
    }

    // fmt::println("First five elements of name2Column: {}", name2Column | std::views::take(5));

    const auto targetIt = name2Column.find(target);
    if (targetIt == name2Column.end())
    {
        throw std::runtime_error(fmt::format("Unknown variable '{}' not found in rules", target));
    }

    // This is a linear constraint problem
    // AP = B
    // where A is the constraint coefficient matrix (the rules)
    // P is the solution, and
    // B is the constraint value matrix

    const int32_t numOfEquations = rules.size();
    const int32_t numOfVariables = name2Column.size();

    Eigen::MatrixXd A(numOfEquations, numOfVariables);
    A.setZero();
    Eigen::MatrixXd B(numOfEquations, 2);
    B.setZero();

    for (int32_t row = 0; row < numOfEquations; ++row)
    {
        // clang-format off
        std::visit(
        [&](const auto& r)
        {
            using T = std::decay_t<decltype(r)>;

            if constexpr (std::is_same_v<T, AbsolutePointRule>)
            {
                // ABC is at 10606,13707
                A(row, get_column(r.node)) = 1.0f;
                B(row, 0) = r.x;
                B(row, 1) = r.y;
            }
            else if constexpr (std::is_same_v<T, RelativePointRule>)
            {
                // BCD is +17,-161 from ABC
                // e.g. ABC - BCD = (17, -161)
                A(row, get_column(r.node)) = 1.0f;
                A(row, get_column(r.ref)) = -1.0f;
                B(row, 0) = r.dx;
                B(row, 1) = r.dy;
            }
            else if constexpr (std::is_same_v<T, MidPointRule>)
            {
                // XYZ is between FGH and CDE
                // e.g., 0.5 * (FGH + CDE) = XYZ
                // e.g., 2 * XYZ - FGH - CDE = 0
                A(row, get_column(r.node)) = 2.0f;
                A(row, get_column(r.ref1)) = -1.0f;
                A(row, get_column(r.ref2))  = -1.0f;
            }
        }, rules[row]);
        // clang-format on
    }

    // Create a solver using orthogonal decomposition and use that to solve matrix P
    Eigen::CompleteOrthogonalDecomposition<Eigen::MatrixXd> solver(A);
    const Eigen::MatrixXd P = solver.solve(B);

    // Find the values of Px and Py
    int32_t targetCol = targetIt->second;
    int32_t targetX = std::llround(P(targetCol, 0));
    int32_t targetY = std::llround(P(targetCol, 1));

    return {targetX, targetY};
}

Point SolvePartTwo(std::istream& input)
{
    const std::string TARGET {"X"};
    const std::vector<PlacementRule> rules = ParseRules(input);

    return SolveLinearSystem(rules, TARGET);
}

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
        TEST_EQ(SolvePartOne(testCase), (Point {10185, 13797}), "Part One Test case #{}", 1);

        fmt::println("Ans one: {}", SolvePartOne(file));
    }

    file.clear();  // clears EOF state
    file.seekg(0); // returns to start of file

    testCase.clear();  // clears EOF state
    testCase.seekg(0); // returns to start of file

    {

        fmt::println("Ans two: {}", SolvePartTwo(file));
    }

    return 0;
}
