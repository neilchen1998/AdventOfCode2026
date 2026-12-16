#pragma once

#include <regex>

// Group 0: acc = acc + 5 if acc < 10
// Group 1: acc
// Group 2: +
// Group 3: 5
// Group 4: <
// Group 5: 10
const std::regex pattern(R"(acc\s*=\s*(acc|-?\d+)\s*([+-])\s*(acc|-?\d+)(?:\s+if\s+acc\s*([<>])\s*(-?\d+))?)");
