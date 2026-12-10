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

struct PasswordInfo
{
    std::string seed;
    size_t start = 0;
    size_t length = 0;
};

PasswordInfo ParseInput(std::istream& input)
{
    PasswordInfo ret {};

    // Seed: bvkfpthd
    const std::regex seedRegex(R"(Seed: (\w+))");

    // Password start: 1392
    const std::regex startRegex(R"(Password start: (\d+))");

    // Password length: 16
    const std::regex lengthRegex(R"(Password length: (\d+))");

    std::string line;
    while (std::getline(input, line))
    {
        std::smatch match;

        if (std::regex_match(line, match, seedRegex))
        {
            ret.seed = match[1].str();
        }
        else if (std::regex_match(line, match, startRegex))
        {
            ret.start = std::stoi(match[1]);
        }
        else if (std::regex_match(line, match, lengthRegex))
        {
            ret.length = std::stoi(match[1]);
        }
    }

    if (input.bad())
    {
        throw std::runtime_error("An I/O error occurred while reading the file.");
    }

    return ret;
}

std::string SolvePartOne(std::istream& input)
{
    const PasswordInfo info = ParseInput(input);

    // fmt::println("Seed: {}\tStart: {}\tLength: {}", info.seed, info.start, info.length);

    std::string cur {};

    cur += info.seed;

    size_t i = 1;
    while (cur.length() < info.start + info.length)
    {
        std::string next = cur.substr(i - 1, i);

        std::reverse(next.begin(), next.end());

        cur += next;

        ++i;
    }

    std::string ret = cur.substr(info.start - 1, info.length);  // the input is 1-based

    return ret;
}

int main()
{
    const std::filesystem::path input_path = "day8/input/day08.txt";
    std::ifstream file {input_path};

    if (!file)
    {
        fmt::println(stderr, "Error: Could not open '{}'\n", input_path.string());
        return 1;
    }

    std::vector<std::string> testInputs {"Seed: abcde", "Password start: 60", "Password length: 8"};

    std::istringstream testCase(JoinLines(testInputs));

    {
                TEST_EQ(SolvePartOne(testCase), ("dceacbed"), "Part One Test case #{}", 1);

        fmt::println("Ans one: {}", SolvePartOne(file));
    }

    file.clear();  // clears EOF state
    file.seekg(0); // returns to start of file

    testCase.clear();  // clears EOF state
    testCase.seekg(0); // returns to start of file

    {

        // fmt::println("Ans two: {}", SolvePartTwo(file));
    }

    return 0;
}
