#include <cassert>
#include <cstdarg>
#include <cstddef>
#include <fmt/core.h>
#include <fmt/ranges.h>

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
