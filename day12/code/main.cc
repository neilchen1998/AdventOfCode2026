#include <cstddef>
#include <filesystem>
#include <fmt/core.h>
#include <fmt/ranges.h>
#include <fstream>
#include <iostream>

#include "common/io/io.hpp"
#include "common/test/test.hpp"
#include "part1.hpp"
// #include "part2.hpp"

int main()
{
    const std::filesystem::path examplePath = "day12/input/example.txt";
    std::ifstream exampleFile {examplePath};

    const std::filesystem::path filePath = "day12/input/day12.txt";
    std::ifstream file {filePath};

    if (!file)
    {
        fmt::println(stderr, "Error: Could not open '{}'\n", filePath.string());
        return 1;
    }

    {
        TEST_EQ(SolvePartOne(exampleFile), 19472200, "Part one test case #{}", 1);

        // fmt::println("Ans one: {}", SolvePartOne(file));
    }

    file.clear();  // clears EOF state
    file.seekg(0); // returns to start of file

    exampleFile.clear();  // clears EOF state
    exampleFile.seekg(0); // returns to start of file

    //     {
    //         TEST_EQ(SolvePartTwo(exampleFile), 40, "Part two test case #{}", 2);
    //
    //         fmt::println("Ans two: {}", SolvePartTwo(file));
    //     }

    return 0;
}
