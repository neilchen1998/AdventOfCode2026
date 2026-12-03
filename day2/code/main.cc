#include <algorithm>
#include <array>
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

constexpr size_t redStep = 0;
constexpr size_t orangeStep = 1;
constexpr size_t yellowStep = 2;
constexpr size_t greenStep = 3;
constexpr size_t blueStep = 4;
constexpr size_t violetStep = 5;
constexpr size_t numOfColours = 6;

size_t FindNextPosition(size_t cur, size_t step)
{
    // cur % numOfColours: On what colour of the colour-wheel am I right now
    // step - (cur % numOfColours): How many steps do I need to go in order to arrive at my destination (can be negative)
    // (step - (cur % numOfColours) + numOfColours) % numOfColours: if the previous result is negative, convert it into positive steps
    size_t ret = cur + (step - (cur % numOfColours) + numOfColours) % numOfColours;

    // If the next step is the same as current, that means we just jump to the next same colour
    if (ret == cur)
    {
        ret += numOfColours;
    }

    return ret;
}

std::uint64_t SolvePartOne(std::istream& input)
{
    std::uint64_t ret = 0;

    std::string instructions;
    getline(input, instructions);

    // fmt::println("First 10 instructions: {:.10}", instructions);

    size_t cur = 0;
    size_t next;

    for (const char instruction : instructions)
    {
        size_t step;
        switch (instruction)
        {
        case 'r':
            step = redStep;
            break;
        case 'o':
            step = orangeStep;
            break;
        case 'y':
            step = yellowStep;
            break;
        case 'g':
            step = greenStep;
            break;
        case 'b':
            step = blueStep;
            break;
        case 'v':
            step = violetStep;
            break;
        default:
            continue;
        }

        next = FindNextPosition(cur, step);

        // fmt::println("Instruction: {}, cur: {}, step: {}, next: {}", instruction, cur, step, next);

        ret += (next - cur);

        cur = next;
    }

    return ret;
}

std::uint64_t SolvePartTwo(std::istream& input)
{
    std::string instructions;
    getline(input, instructions);

    std::array<uint16_t, 6> cnts {};
    for (const char instruction : instructions)
    {
        switch (instruction)
        {
        case 'r':
            ++cnts[0];
            break;
        case 'o':
            ++cnts[1];
            break;
        case 'y':
            ++cnts[2];
            break;
        case 'g':
            ++cnts[3];
            break;
        case 'b':
            ++cnts[4];
            break;
        case 'v':
            ++cnts[5];
            break;
        default:
            continue;
        }
    }

    // fmt::println("First 10 instructions: {:.10}", instructions);

    size_t cur = 0;
    size_t numOfInstructions = instructions.length();

    while (numOfInstructions > 0)
    {
        // Figure out all the six options that we have
        std::array<uint16_t, 6> candidates {};
        candidates[0] = (cnts[0] > 0) ? FindNextPosition(cur, redStep) : 0;
        candidates[1] = (cnts[1] > 0) ? FindNextPosition(cur, orangeStep) : 0;
        candidates[2] = (cnts[2] > 0) ? FindNextPosition(cur, yellowStep) : 0;
        candidates[3] = (cnts[3] > 0) ? FindNextPosition(cur, greenStep) : 0;
        candidates[4] = (cnts[4] > 0) ? FindNextPosition(cur, blueStep) : 0;
        candidates[5] = (cnts[5] > 0) ? FindNextPosition(cur, violetStep) : 0;

        // Find the option that can take us the furthest and its index
        auto it = std::max_element(candidates.begin(), candidates.end());
        size_t maxIdx = static_cast<size_t>(it - candidates.begin());

        // Move to the next step
        cur = candidates[maxIdx];
        --cnts[maxIdx];
        --numOfInstructions;

        // Being greedy and just exhaust all the instructions since we can jump 6 steps by choosing the same colour
        if (cnts[maxIdx] > 0)
        {
            cur += (numOfColours * cnts[maxIdx]);
            numOfInstructions -= cnts[maxIdx];
            cnts[maxIdx] = 0; // resets the instructions
        }
    }

    return static_cast<uint64_t>(cur);
}

int main()
{
    const std::filesystem::path input_path = "day2/input/day02.txt";
    std::ifstream file {input_path};

    if (!file)
    {
        fmt::println(stderr, "Error: Could not open '{}'\n", input_path.string());
        return 1;
    }

    {
        std::vector<std::string> testInputs = {"roygbv\n", "vbgyor\n", "vvvvvv\n"};
        std::vector<uint8_t> expecteds = {11, 30, 35};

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
        std::vector<std::string> testInputs = {"vrvbvg\n", "groovyyoyo\n", "roygbvroygbvroygbv\n"};
        std::vector<uint8_t> expecteds = {33, 55, 103};

        for (size_t i = 0; i < testInputs.size(); ++i)
        {
            std::istringstream testCase(testInputs[i]);

            TEST_EQ(SolvePartTwo(testCase), expecteds[i], "Part Two: Test case #{}", i);
        }

        fmt::println("Ans two: {}", SolvePartTwo(file));
    }

    return 0;
}
