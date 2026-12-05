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
#include <ranges>
#include <sstream>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

#include "common/io/io.hpp"
#include "common/test/test.hpp"

// A callable that takes uint64_t as input and returns uint64_t as output
using Operation = std::function<uint64_t(uint64_t)>;

auto bskpFunc = [](std::uint64_t input) -> uint64_t { return input / 10; };

auto octFunc = [](std::uint64_t input) -> uint64_t {
    uint64_t ret = 0;
    uint64_t multiplicands = 1;

    if (input == 0)
    {
        return 0;
    }

    while (input > 0)
    {
        ret += (input % 8) * multiplicands;
        input /= 8;
        multiplicands *= 10;
    }

    return ret;
};

auto multiplicationFunc = [](std::uint64_t input, uint64_t multiplicand) -> uint64_t { return input * multiplicand; };

auto divisionFunc = [](std::uint64_t input, uint64_t divisor) -> uint64_t {
    if (divisor == 0)
    {
        throw std::runtime_error("Division by zero");
    }

    return input / divisor;
};

auto subFunc = [](std::uint64_t input, uint64_t before, uint64_t after) -> uint64_t {
    std::string str = std::to_string(input);

    for (char& c : str)
    {
        if (c == before + '0')
        {
            c = after + '0';
        }
    }

    return std::stoull(str);
};

auto addDigitFunc = [](std::uint64_t input, uint64_t digit) -> uint64_t { return input * 10 + digit; };

std::vector<Operation> GetOps(std::istream& input)
{
    // All available operations
    std::vector<Operation> operations;

    // Special operations
    bool bksp = false;
    bool oct = false;

    std::string command;
    while (input >> command)
    {
        command = command.substr(1, command.size() - 2);

        // fmt::println("Command: {}", command);

        // We store the operation functions based on the inputs
        // Since each operation has its own unique signature, e.g., some have additional arguments,
        // we need to use a lambda to wrap them
        if (!bksp && command == "bksp")
        {
            operations.push_back(bskpFunc);
            bksp = true;
        }
        else if (!oct && command == "oct")
        {
            operations.push_back(octFunc);
            oct = true;
        }
        else if (command.front() == '*')
        {
            uint64_t multiplicand = std::stoull(command.substr(1, command.size()));
            operations.push_back([=](uint64_t input) { return multiplicationFunc(input, multiplicand); });
        }
        else if (command.front() == '/')
        {
            uint64_t divisor = std::stoull(command.substr(1, command.size()));
            operations.push_back([=](uint64_t input) { return divisionFunc(input, divisor); });
        }
        else if (size_t pos = command.find("->"); pos != std::string::npos)
        {
            uint64_t before = std::stoull(command.substr(0, pos));
            uint64_t after = std::stoull(command.substr(pos + 2));

            // fmt::println("Before: {}, after: {}", before, after);

            operations.push_back([=](uint64_t input) { return subFunc(input, before, after); });
        }
        else
        {
            uint64_t num = std::stoull(command);

            operations.push_back([=](uint64_t input) { return addDigitFunc(input, num); });
        }
    }

    if (!input.eof())
    {
        throw std::runtime_error("Invalid input format");
    }

    return operations;
}

void DFSOne(const std::vector<Operation>& operations, uint64_t curNum, std::unordered_set<uint64_t>& results, std::size_t cnt = 0)
{
    if (cnt == 3)
    {
        return;
    }

    for (const auto& op : operations)
    {
        std::uint64_t nextNum = op(curNum);

        results.insert(nextNum);

        DFSOne(operations, nextNum, results, cnt + 1);
    }
}

void DFSTwo(const std::vector<Operation>& operations, uint64_t curNum, std::unordered_set<uint64_t>& results, std::unordered_set<uint64_t>& visited)
{
    // Check if we have visited this number already
    if (auto [_, inserted] = visited.insert(curNum); !inserted)
    {
        return;
    }

    for (const auto& op : operations)
    {
        std::uint64_t nextNum = op(curNum);

        // Only keep exploring if and only if the length of the number is less than or equal to 4 digits
        if (size_t digits = std::to_string(nextNum).length(); digits <= 4)
        {
            results.insert(nextNum);

            DFSTwo(operations, nextNum, results, visited);
        }
    }
}

std::uint64_t SolvePartOne(std::istream& input)
{
    std::unordered_set<uint64_t> uniqueResults;

    std::vector<Operation> operations = GetOps(input);

    uint64_t curNum = 0;

    DFSOne(operations, curNum, uniqueResults);

    // fmt::println("Unique result: {}", uniqueResults);

    return std::accumulate(uniqueResults.begin(), uniqueResults.end(), std::uint64_t {0});
}

std::uint64_t SolvePartTwo(std::istream& input)
{
    std::unordered_set<uint64_t> uniqueResults;
    std::unordered_set<uint64_t> visited;

    std::vector<Operation> operations = GetOps(input);

    uint64_t curNum = 0;

    // This is similar to part one but the only difference is the stopping condition
    // In this case, we stop when we have visited all numbers that are at most 4 digits long
    DFSTwo(operations, curNum, uniqueResults, visited);

    return std::accumulate(uniqueResults.begin(), uniqueResults.end(), std::uint64_t {0});
}

int main()
{
    const std::filesystem::path input_path = "day5/input/day05.txt";
    std::ifstream file {input_path};

    if (!file)
    {
        fmt::println(stderr, "Error: Could not open '{}'\n", input_path.string());
        return 1;
    }

    std::vector<std::string> testInputs {"[9] [*9] [/2] [1->9] [oct] [bksp]"};
    std::istringstream testCase(JoinLines(testInputs));

    {
        TEST_EQ(SolvePartOne(testCase), 4268, "Part One Test case #{}", 1);

        fmt::println("Ans one: {}", SolvePartOne(file));
    }

    file.clear();  // clears EOF state
    file.seekg(0); // returns to start of file

    testCase.clear();  // clears EOF state
    testCase.seekg(0); // returns to start of file

    {
        TEST_EQ(SolvePartTwo(testCase), 35332647, "Part Two Test case #{}", 1);

        fmt::println("Ans two: {}", SolvePartTwo(file));
    }

    return 0;
}
