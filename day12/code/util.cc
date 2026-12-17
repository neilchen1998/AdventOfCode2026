#include "util.hpp"

#include <algorithm>
#include <array>
#include <cassert>
#include <compare>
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
#include <regex>
#include <sstream>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

///@brief Checks if the given line belows to the mundane section of the blueprint
///
/// A line belows to a mundane section if and only if all characters in that line are either '#' or '.'
///
/// @param line The given line
/// @return TRUE if the given line belows to the mundane section
bool IsMundaneSection(const std::string& line)
{
    return !line.empty() && std::all_of(line.begin(), line.end(), [](char c) { return c == '#' || c == '.'; });
}

RoomMap ParseRoomBlueprints(std::istream& input)
{
    RoomMap rooms;
    static const std::regex roomNamePattern(R"re(Room "(.)":)re");

    std::string line;
    char cur = '\0';

    while (std::getline(input, line))
    {
        if (line.empty())
        {
            continue;
        }

        // Use regex to capture the name of the room
        std::smatch match;
        if (std::regex_search(line, match, roomNamePattern))
        {
            cur = match[1].str().front();
            rooms.try_emplace(cur, RoomEntry {});
            continue;
        }

        if (cur == '\0')
        {
            continue;
        }

        auto& entry = rooms.at(cur);
        if (IsMundaneSection(line))
        {
            entry.mundane.push_back(line);
        }
        else
        {
            entry.recursive.push_back(line);
        }
    }

    return rooms;
}
