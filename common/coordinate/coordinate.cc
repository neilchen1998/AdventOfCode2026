#include "coordinate.hpp"
#include <cstdint>

uint64_t FindShortestPath(const GridMap& map, const Point& start, const Point& goal)
{
    const size_t R = map.size();
    const size_t C = map.front().length();

    uint64_t ret = std::numeric_limits<uint64_t>::max();

    std::vector<std::vector<bool>> visited(R, std::vector<bool>(C, false));
    std::vector<Point> cur {start};

    auto dfs = [&](auto& self, Point cur, uint64_t curStepCnt) {
        if (curStepCnt >= ret)
        {
            return;
        }

        uint64_t manhattanDist = goal.GetManhattanDist(cur);
        if (curStepCnt + manhattanDist >= ret)
        {
            return;
        }

        if (cur == goal)
        {
            ret = curStepCnt;
            return;
        }

        for (const auto& dir : dirOffsets)
        {
            const int16_t u = static_cast<int16_t>(cur.row) + dir.first;
            const int16_t v = static_cast<int16_t>(cur.col) + dir.second;

            if (u < 0 || u >= R || v < 0 || v >= C || map[u][v] == '#')
            {
                continue;
            }

            Point next {static_cast<size_t>(u), static_cast<size_t>(v)};

            if (visited[next.row][next.col])
            {
                continue;
            }

            visited[next.row][next.col] = true;
            self(self, next, curStepCnt + 1);
            visited[next.row][next.col] = false;
        }
    };

    visited[start.row][start.col] = true;
    dfs(dfs, start, 0);

    return ret;
}
