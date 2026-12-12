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
#include <random>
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
#include "part1.hpp"

uint64_t SolvePartTwo(std::istream& input)
{
    return {};
}

int main()
{
    const std::filesystem::path filePath = "day9/input/day09.txt";
    std::ifstream file {filePath};

    if (!file)
    {
        fmt::println(stderr, "Error: Could not open '{}'\n", filePath.string());
        return 1;
    }

    // clang-format off
    std::vector<std::string> testInputs
    {
        "..........",
        ".|.F..|...",
        "..|....-..",
        "...L.F-..J",
        "L...#...-.",
        ".....-...|",
        "..7#L..|..",
        "|.........",
        "..||..-.-.",
        "..........",
    };
    // clang-format on

    std::istringstream testCase(JoinLines(testInputs));

    {
        TEST_EQ(SolvePartOne(testCase), 1853455, "Part one test case #{}", 1);

        fmt::println("Ans one: {}", SolvePartOne(file));
    }

    file.clear();  // clears EOF state
    file.seekg(0); // returns to start of file

    testCase.clear();  // clears EOF state
    testCase.seekg(0); // returns to start of file

    //     {
    //         TEST_EQ(SolvePartTwo(testCase), 2663193, "Part two test case #{}", 1);
    //
    //         fmt::println("Ans two: {}", SolvePartTwo(file));
    //     }

    return 0;
}
