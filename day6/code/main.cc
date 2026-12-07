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
#include <numeric>
#include <optional>
#include <queue>
#include <ranges>
#include <sstream>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

#include "common/io/io.hpp"
#include "common/test/test.hpp"

struct Point
{
    size_t x {};
    size_t y {};

    uint64_t operator-(const Point& other) const noexcept
    {
        const uint64_t dx = (x >= other.x) ? (x - other.x) : (other.x - x);
        const uint64_t dy = (y >= other.y) ? (y - other.y) : (other.y - y);
        return dx + dy;
    }

    bool operator==(const Point&) const = default;
};

template <>
struct fmt::formatter<Point> : fmt::formatter<std::string_view>
{
    auto format(const Point& p, fmt::format_context& ctx) const
    {
        return fmt::format_to(ctx.out(), "({}, {})", p.x, p.y);
    }
};

std::unordered_map<size_t, std::vector<size_t>> GenerateMap(std::istream& input)
{
    std::unordered_map<size_t, std::vector<size_t>> ret;

    std::string line;
    while (std::getline(input, line))
    {
        int key, value;
        char dash = '-', comma = ',';

        std::stringstream ss(line);

        if (!(ss >> key >> dash))
        {
            continue;
        }

        while (ss >> value)
        {
            ret[key].push_back(value);

            // Check if there is a comma at the end
            // if not then we break
            if (!(ss >> comma))
            {
                break;
            }
        }
    }

    if (!input.eof())
    {
        throw std::runtime_error("Invalid input format");
    }

    return ret;
}

/// Calculates the eccentricity of a vertex in a given graph (unweighted).
///
/// This function uses BFS with an std::queue that travels from start to the entire graph.
/// It uses an std::unordered_map to keep track of the distances (which also tracks if we have visited a vertex or not).
///
/// @param graph An adjacency map that represents the graph.
/// @param start The vertex from which distances are measured.
/// @return The largest shortest-path distance from start vertex.
uint32_t CalculateEccentricity(const std::unordered_map<size_t, std::unordered_set<size_t>>& graph, size_t start)
{
    uint32_t eccentricity = 0;
    std::unordered_map<size_t, uint32_t> distances;
    distances[start] = 0;

    std::queue<size_t> q;
    q.push(start);

    while (!q.empty())
    {
        size_t u = q.front();
        q.pop();

        if (auto it = graph.find(u); it != graph.end())
        {
            for (const auto& v : it->second)
            {
                if (distances.find(v) == distances.end())
                {
                    distances[v] = distances[u] + 1;
                    eccentricity = std::max(distances[v], eccentricity);
                    q.push(v);
                }
            }
        }
    }

    return eccentricity;
}

std::unordered_map<size_t, std::unordered_set<size_t>> GenerateAdjacenyGraph(const std::unordered_map<size_t, std::vector<size_t>>& map)
{
    std::unordered_map<size_t, std::unordered_set<size_t>> graph;
    for (const auto& [u, neighbours] : map)
    {
        for (size_t v : neighbours)
        {
            graph[u].insert(v);
            graph[v].insert(u);
        }
    }

    return graph;
}

/// @brief Maps a 2D point from an affine coordinate space into real-world coordinates using three corresponding reference points.
///
/// Constructs a 2D affine transformation matrix from two sets of three corresponding reference vertices.
/// Using homogeneous coordinates, the transformation matrix $T$ is solved directly via:
///
/// $$T = W \cdot A^{-1}$$
///
/// where $A$ and $W$ are $3 \times 3$ matrices whose columns are the homogeneous coordinates $(x, y, 1)^T$ of the affine and world reference points,
/// respectively. The input point is then projected by $T$ and rounded to the nearest non-negative integer grid index.
///
/// @param worldRefPts  Three reference points in real-world space.
/// @param affineRefPts Three corresponding reference points in the affine space.
/// @param pt           Input point in affine space to transform.
/// @return Rounded non-negative index coordinates in world space.
/// @throws std::runtime_error If the affine reference points are collinear or produce a singular matrix.
/// @throws std::out_of_range If a transformed coordinate is non-finite, negative, or exceeds std::size_t max.
Point FindRealCoordinate(const std::array<Point, 3>& worldRefPts, const std::array<Point, 3>& affineRefPts, const Point& pt)
{
    // Build homogeneous coordinate matrices (points stored as columns).
    Eigen::Matrix3d affineM;
    Eigen::Matrix3d worldM;

    for (int i = 0; i < 3; ++i)
    {
        affineM(0, i) = affineRefPts[i].x;
        affineM(1, i) = affineRefPts[i].y;
        affineM(2, i) = 1.0;

        worldM(0, i) = worldRefPts[i].x;
        worldM(1, i) = worldRefPts[i].y;
        worldM(2, i) = 1.0;
    }

    // Calculate the affine transformation (from affinity to real world)
    Eigen::FullPivLU<Eigen::Matrix3d> lu(affineM);
    if (!lu.isInvertible())
    {
        throw std::runtime_error("Affinity reference points are collinear or degenerate.");
    }
    Eigen::Matrix3d T = worldM * lu.inverse();

    // Transform affinity point into real-world coordinates.
    Eigen::Vector3d p(pt.x, pt.y, 1.0);
    Eigen::Vector3d result = T * p;

    auto toSizeT = [](double value) -> std::size_t {
        if (!std::isfinite(value) || value < 0.0 || value > static_cast<double>(std::numeric_limits<std::size_t>::max()))
        {
            throw std::out_of_range("Transformed coordinate is out of range.");
        }

        return static_cast<std::size_t>(std::round(value));
    };

    return {toSizeT(result.x()), toSizeT(result.y())};
}

std::size_t SolvePartOne(std::istream& input)
{
    std::unordered_map<size_t, std::vector<size_t>> map = GenerateMap(input);

    // for (const auto& [key, values] : map)
    // {
    //     fmt::println("Key: {}, value(s): {}", key, values);
    // }

    // Make the graph undirected
    std::unordered_map<size_t, std::unordered_set<size_t>> graph = GenerateAdjacenyGraph(map);

    // Find the eccentricity value for each node
    std::unordered_map<size_t, uint32_t> eccentricities;
    for (const auto& [u, _] : graph)
    {
        eccentricities[u] = CalculateEccentricity(graph, u);
    }

    // A lambda that sorts based on the value inside the key-value pair
    // If there is a tie, then use the key to break the tie
    auto cmp = [](const auto& a, const auto& b) { return std::tie(a.second, a.first) < std::tie(b.second, b.first); };

    // std::vector<std::pair<size_t, uint32_t>> sortedEccentricities(eccentricities.begin(), eccentricities.end());
    // std::partial_sort(sortedEccentricities.begin(), sortedEccentricities.begin() + 5, sortedEccentricities.end(), cmp);
    // fmt::println("Five lowest pairs: {}", sortedEccentricities | std::views::take(5));

    // Find the element such that it has the lowest eccentricity value
    auto minIt = std::min_element(eccentricities.begin(), eccentricities.end(), cmp);

    return minIt->first;
}

Point SolvePartTwo(std::istream& input, const std::array<Point, 3>& knowns, size_t target = 2026)
{
    std::unordered_map<size_t, std::vector<size_t>> map = GenerateMap(input);

    // Make the graph undirected
    std::unordered_map<size_t, std::unordered_set<size_t>> graph = GenerateAdjacenyGraph(map);

    const size_t N = graph.size();
    const std::size_t sqrtN = static_cast<std::size_t>(std::llround(std::sqrt(static_cast<double>(N))));
    if (sqrtN * sqrtN != N)
    {
        throw std::invalid_argument("The size of the graph must be a perfect square");
    }

    // Find any corner node (degree of 2)
    size_t startCornerIdx = 0;
    for (const auto& [u, neighbours] : graph)
    {
        if (neighbours.size() == 2)
        {
            startCornerIdx = u;
            break;
        }
    }

    std::vector<std::vector<size_t>> affineMap(sqrtN, std::vector<size_t>(sqrtN));
    std::unordered_set<size_t> visited;

    affineMap[0][0] = startCornerIdx;
    visited.insert(startCornerIdx);

    // Pick any neighbour of start corner node
    // and put it in the same row to the right of the corner
    size_t nextIdx = *graph[startCornerIdx].begin();
    affineMap[0][1] = nextIdx;
    visited.insert(nextIdx);

    // Fill the 0th row
    for (size_t i = 2; i < sqrtN; ++i)
    {
        // The node to the left of the current position
        size_t prev = affineMap[0][i - 1];

        // Loop through all neighbours of the node to the left
        // and grab the first node that is on the boundary (degree of 2 and 3)
        for (size_t neighbour : graph[prev])
        {
            if (!visited.count(neighbour) && (graph[neighbour].size() == 2 || graph[neighbour].size() == 3))
            {
                affineMap[0][i] = neighbour;
                visited.insert(neighbour);
                break;
            }
        }
    }

    // Fill the rest of the rows
    for (size_t row = 1; row < sqrtN; ++row)
    {
        for (size_t col = 0; col < sqrtN; ++col)
        {
            size_t above = affineMap[row - 1][col];
            for (size_t neighbour : graph[above])
            {
                if (!visited.count(neighbour))
                {
                    affineMap[row][col] = neighbour;
                    visited.insert(neighbour);
                    break;
                }
            }
        }
    }

    // Record the ID of each node on the affine map
    std::unordered_map<size_t, Point> pts;
    for (size_t row = 0; row < sqrtN; ++row)
    {
        for (size_t col = 0; col < sqrtN; ++col)
        {
            pts[affineMap[row][col]] = {row, col};
        }
    }

    std::array<Point, 3> affinity {pts[1], pts[2], pts[3]};

    return FindRealCoordinate(knowns, affinity, pts[target]);
}

int main()
{
    const std::filesystem::path input_path = "day6/input/day06.txt";
    std::ifstream file {input_path};

    if (!file)
    {
        fmt::println(stderr, "Error: Could not open '{}'\n", input_path.string());
        return 1;
    }

    std::vector<std::string> testInputs {"7-8", "6-9,8", "1-4,6", "5-7,6,2", "9-2,4", "3-1", "8-3"};
    std::istringstream testCase(JoinLines(testInputs));

    {
        TEST_EQ(SolvePartOne(testCase), 6, "Part One Test case #{}", 1);

        fmt::println("Ans one: {}", SolvePartOne(file));
    }

    file.clear();  // clears EOF state
    file.seekg(0); // returns to start of file

    testCase.clear();  // clears EOF state
    testCase.seekg(0); // returns to start of file

    {
        const std::array<Point, 3> testKnowns {{{11, 20}, {10, 22}, {12, 20}}};
        // TEST_EQ(SolvePartTwo(testCase, testKnowns, 7), (Point {12, 22}), "Part Two Test case #{}", 1);

        const std::array<Point, 3> knowns {{{47, 30}, {29, 59}, {56, 35}}};

        fmt::println("Ans two: {}", SolvePartTwo(file, knowns));
    }

    return 0;
}
