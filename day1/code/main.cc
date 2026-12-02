#include <algorithm>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fmt/core.h>
#include <fmt/ranges.h>
#include <fstream>
#include <iostream>
#include <optional>
#include <ranges>
#include <sstream>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

std::uint64_t SolvePartOne(std::istream& input)
{
    std::uint64_t ret = 1;
    std::unordered_map<uint64_t, uint16_t> cnts;

    std::uint64_t num;
    while (input >> num)
    {
        ++cnts[num];
    }

    // fmt::println("Cnts: {}", cnts);

    std::vector<std::pair<uint64_t, uint16_t>> entries(cnts.begin(), cnts.end());

    // Use std::partial_sort since we only care about the top 3 most frequent numbers
    std::partial_sort(entries.begin(), entries.begin() + 3, entries.end(), [](const auto& a, const auto& b) {
        if (a.second != b.second)
        {
            return a.second > b.second;
        }
        return a.first < b.first;
    });

    // Only take the first three entries
    for (const auto& entry : entries | std::views::take(3))
    {
        ret *= entry.first;
    }

    return ret;
}

std::uint64_t SolvePartTwo(std::istream& input)
{
    std::uint64_t ret = 1;
    std::unordered_map<uint64_t, uint16_t> cnts;

    std::uint64_t num;
    while (input >> num)
    {
        ++cnts[num];
    }

    // fmt::println("Cnts: {}", cnts);

    std::vector<std::pair<uint64_t, uint16_t>> entries(cnts.begin(), cnts.end());

    std::partial_sort(entries.begin(), entries.begin() + 3, entries.end(), [](const auto& a, const auto& b) {
        if (a.second != b.second)
        {
            return a.second < b.second;
        }
        return a.first > b.first;
    });

    // Only take the first three entries
    for (const auto& entry : entries | std::views::take(3))
    {
        ret *= entry.first;
    }

    return ret;
}

int main()
{
    const std::filesystem::path input_path = "day1/input/day01.txt";
    std::ifstream file {input_path};

    if (!file)
    {
        fmt::println(stderr, "Error: Could not open '{}'\n", input_path.string());
        return 1;
    }

    fmt::println("Ans one: {}", SolvePartOne(file));

    file.clear();  // clears EOF state
    file.seekg(0); // returns to start of file

    fmt::println("Ans two: {}", SolvePartTwo(file));

    return 0;
}
