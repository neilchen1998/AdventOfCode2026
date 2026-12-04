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
#include <optional>
#include <ranges>
#include <sstream>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

#define TEST_EQ(actual, expected, ...)                                                                                                               \
    do                                                                                                                                               \
    {                                                                                                                                                \
        auto a = (actual);                                                                                                                           \
        auto e = (expected);                                                                                                                         \
        if (a != e)                                                                                                                                  \
        {                                                                                                                                            \
            std::cerr << fmt::format("Test failed: {} (expected {}, got {})", fmt::format(__VA_ARGS__), e, a) << '\n';                               \
            std::abort();                                                                                                                            \
        }                                                                                                                                            \
    } while (false)

std::string JoinLines(const std::vector<std::string>& lines)
{
    std::string out;
    for (const std::string& line : lines)
    {
        out += line;
        out.push_back('\n');
    }
    return out;
}

size_t FindShortestPeriod(const std::string& str)
{
    size_t len = str.length();

    // Loop through different period length
    for (size_t k = 1; k <= len; ++k)
    {
        // This boolean variable helps us to jump from the most inner loop back to the most outer loop
        bool isValid = true;

        // Loop through each character in a chunk
        for (size_t j = 0; j < k; ++j)
        {
            // This denotes the first know character (other than '?') among chunks
            // If we encounter a character in a later chunk that does not match a character in the first chunk
            // then we break and jump back to the most outer loop and increase the period length by one
            char firstKnownColour = '\0';

            // Loop through each chunk
            for (size_t i = j; i < len; i += k)
            {
                char c = str[i];
                if (c != '?')
                {
                    if (firstKnownColour == '\0')
                    {
                        firstKnownColour = c;
                    }
                    else if (firstKnownColour != c)
                    {
                        isValid = false;
                        break;
                    }
                }
            }

            // Jump back to the most outer loop if we fail in the inner loop
            if (!isValid)
            {
                break;
            }
        }

        // Early return
        if (isValid)
        {
            return k;
        }
    }

    return len;
}

std::uint64_t SolvePartOne(std::istream& input)
{
    std::uint64_t ret = 0;
    std::vector<std::string> targets;

    std::string line;
    while (std::getline(input, line))
    {
        targets.push_back(line);
    }

    // fmt::println("Targets (first five targets): {}", targets | std::views::take(5));

    for (const std::string& target : targets)
    {
        ret += FindShortestPeriod(target);
    }

    return ret;
}

std::uint64_t SolvePartTwo(std::istream& input)
{
    std::string target;

    std::string line;
    while (std::getline(input, line))
    {
        line.erase(std::remove(line.begin(), line.end(), '\0'), line.end()); // removes the null terminator at the end

        target += line;
    }

    return FindShortestPeriod(target);
}

int main()
{
    const std::filesystem::path input_path = "day4/input/day04.txt";
    std::ifstream file {input_path};

    if (!file)
    {
        fmt::println(stderr, "Error: Could not open '{}'\n", input_path.string());
        return 1;
    }

    {
        std::vector<std::string> testInputs {"rgbrgbrgbr", "o??v???y", "??bg?v??"};
        std::vector<uint8_t> expecteds = {3, 5, 4};

        for (size_t i = 0; i < testInputs.size(); ++i)
        {
            std::istringstream testCase(testInputs[i]);

            TEST_EQ(SolvePartOne(testCase), expecteds[i], "Part One Test case #{}", i);
        }

        fmt::println("Ans one: {}", SolvePartOne(file));
    }

    file.clear();  // clears EOF state
    file.seekg(0); // returns to start of file

    {
        std::vector<std::string> testInputs {"rro??", "?g",    "?g???",    "??r?????", "??g?", "??",    "yy?v?o",
                                             "???v",  "b?g??", "?y??v?or", "????r?o",  "??",   "?????", "?r??v?r"};

        std::istringstream testCase(JoinLines(testInputs));

        TEST_EQ(SolvePartTwo(testCase), 16, "Part Two Test case #{}", 1);

        fmt::println("Ans two: {}", SolvePartTwo(file));
    }

    return 0;
}
