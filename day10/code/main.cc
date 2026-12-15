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
#include "part2.hpp"

int main()
{
    const std::filesystem::path examplePath = "day10/input/example.txt";
    std::ifstream exampleFile {examplePath};

    const std::filesystem::path filePath = "day10/input/day10.txt";
    std::ifstream file {filePath};

    if (!file)
    {
        fmt::println(stderr, "Error: Could not open '{}'\n", filePath.string());
        return 1;
    }

    //     {
    //         TEST_EQ(SolvePartOne(exampleFile), 48384, "Part one test case #{}", 1);
    //
    //         fmt::println("Ans one: {}", SolvePartOne(file));
    //     }

    file.clear();  // clears EOF state
    file.seekg(0); // returns to start of file

    exampleFile.clear();  // clears EOF state
    exampleFile.seekg(0); // returns to start of file

    {
        TEST_EQ(SolvePartTwo(exampleFile), (21 * 16 * 34), "Part two test case #{}", 2);

        fmt::println("Ans two: {}", SolvePartTwo(file));
    }

    return 0;
}
