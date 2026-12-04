#include "io.hpp"

#include <string>
#include <vector>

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
