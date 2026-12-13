#include "part2.hpp"

#include <array>
#include <cadical.hpp>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <istream>
#include <stdexcept>
#include <stack>
#include <string>
#include <utility>
#include <vector>

#include "util.hpp"

std::string GetTileDirections(char tile)
{
    switch (tile)
    {
    case '.':
        return "?";
    case '|':
        return "UD";
    case '-':
        return "LR";
    case 'F':
        return "DR";
    case '7':
        return "DL";
    case 'L':
        return "UR";
    case 'J':
        return "UL";
    case '#':
        return "";

    default:
        throw std::runtime_error("Unknown tile");
    }
}

char GetDirectionChar(Direction dir)
{
    switch (dir)
    {
    case Direction::Up:
        return 'U';
    case Direction::Left:
        return 'L';
    case Direction::Down:
        return 'D';
    case Direction::Right:
        return 'R';
    }

    throw std::runtime_error("Invalid direction");
}

Direction GetOppositeDirection(Direction dir)
{
    switch (dir)
    {
    case Direction::Up:
        return Direction::Down;
    case Direction::Left:
        return Direction::Right;
    case Direction::Down:
        return Direction::Up;
    case Direction::Right:
        return Direction::Left;
    }

    throw std::runtime_error("Invalid direction");
}

char GetPipeChar(bool up, bool left, bool down, bool right)
{
    if (up && down)
        return '|';
    if (left && right)
        return '-';
    if (down && right)
        return 'F';
    if (down && left)
        return '7';
    if (up && right)
        return 'L';
    if (up && left)
        return 'J';

    throw std::runtime_error("Invalid pipe connections");
}

void AddExactlyTwo(CNF& cnf, const std::vector<int>& edges)
{
    const size_t N = edges.size();

    // This is possibility (a) where the grid is connected with its horizontal neighbours:
    //   +-------+
    //   |       |
    // --|       |--
    //   |       |
    //   +-------+
    //
    // This is possibility (b) where the grid is connected with its vertical neighbours:
    //     |
    //     |
    // +-------+
    // |       |
    // |       |
    // +-------+
    //     |
    //     |
    //
    // That means that (x_0 ^ x_1) v (x_0 ^ x_2) v (x_0 ^ x_1) v (x_0 ^ x_2)
    // and we need to do that for each edge
    std::vector<int> clause;

    // Recursively generates all combinations of size k from edges[start..N-1]
    // using backtracking and appends each completed combination to cnf.
    auto generate = [&](auto& self, size_t start, size_t k) mutable -> void {
        // End condition
        if (k == 0)
        {
            cnf.add(clause);
            return;
        }

        const size_t limit = N - k;
        for (size_t i = start; i <= limit; ++i)
        {
            clause.push_back(edges[i]); // picks a candidate
            self(self, i + 1, k - 1);
            clause.pop_back(); // removes a candidate
        }
    };

    generate(generate, 0, N - 1);

    // We also need to add clauses to prevent this from happening:
    //       |
    //       |
    //   +-------+
    //   |       |
    // --|       |--
    //   |       |
    //   +-------+
    //
    // In order to convert this condition to a clause, we can think what should NOT happen:
    // (i)   We do NOT want all three variables to be TRUE at the same time => ~(x_0 U x_1 U x_2)
    // (ii)  We can now use De Morgan's laws (~(P U Q) = ~P ^ ~Q) => (~x_0 ^ ~x_1 ^ ~x_2)
    for (size_t i = 0; i < N; ++i)
    {
        for (size_t j = i + 1; j < N; ++j)
        {
            for (size_t k = j + 1; k < N; ++k)
            {
                cnf.add({-edges[i], -edges[j], -edges[k]});
            }
        }
    }
}

void AddClauseToSolver(CaDiCaL::Solver& solver, const std::vector<int>& clause)
{
    for (int literal : clause)
    {
        solver.add(literal);
    }

    solver.add(0);
}

void AddCNFToSolver(CaDiCaL::Solver& solver, const CNF& cnf)
{
    for (const auto& clause : cnf.clauses)
    {
        AddClauseToSolver(solver, clause);
    }
}

SATResult GetSATModel(CaDiCaL::Solver& solver, int variableCount)
{
    const int result = solver.solve();

    // Check the status code
    if (result == 20) // UNSAT (unsatisfiable)
    {
        return {};
    }

    if (result != 10) // UNKNOWN
    {
        throw std::runtime_error("CaDiCaL could not determine satisfiability");
    }

    SATResult sat;
    sat.satisfiable = true;
    sat.model.resize(variableCount + 1);

    // NOTE: DIMACS / CaDiCaL variables are 1-based
    for (int var = 1; var <= variableCount; ++var)
    {
        sat.model[var] = (solver.val(var) > 0);
    }

    return sat;
}

/// @brief Finds all connected components in an undirected graph using iterative DFS.
///
/// @param adjacencyList A vector of djacency lists representing the graph.
/// @return A vector of connected components where each component contains
// the vertex indices belonging to that component
ConnectedComponents FindConnectedComponents(const std::vector<std::vector<AdjacentVertex>>& adjacencyList)
{
    const size_t N = adjacencyList.size();

    std::vector<bool> visited(N, false);

    ConnectedComponents ret;

    // Loop through all components
    for (size_t i = 0; i < N; ++i)
    {
        if (visited[i])
        {
            continue;
        }

        // Use DFS to explore all connected vertices within the current component
        std::vector<int> componentVertices;
        std::stack<int> s;

        s.push(i);
        visited[i] = true;

        while (!s.empty())
        {
            const int cur = s.top();
            s.pop();

            componentVertices.push_back(cur);

            for (const auto& adjacentVertex : adjacencyList[cur])
            {
                const int neighborVertex = adjacentVertex.vertex;

                if (visited[neighborVertex])
                {
                    continue;
                }

                visited[neighborVertex] = true;
                s.push(neighborVertex);
            }
        }

        ret.push_back(std::move(componentVertices));
    }

    return ret;
}

uint64_t SolvePartTwo(std::istream& input)
{
    const Puzzle puzzle = ParsePuzzle(input);

    if (puzzle.empty() || puzzle.front().empty())
    {
        throw std::runtime_error("Empty puzzle");
    }

    const size_t R = puzzle.size();
    const size_t C = puzzle.front().size();

    for (const auto& row : puzzle)
    {
        if (C != row.size())
        {
            throw std::runtime_error("Puzzle is not rectangular");
        }
    }

    auto is_within = [&](int r, int c) -> bool { return r >= 0 && r < R && c >= 0 && c < C; };

    CNF cnf;

    // We need to store the SAT variables
    // There are two groups: horizontal and vertical
    //
    // horizontalEdges[0][0] denotes if (0, 0) is connected to (0, 1)
    // horizontalEdges[0][0] = 0 means that this cell is NOT connected to its horizontal neighbour
    // horizontalEdges[0][0] = 0 means that this cell is connected to its horizontal neighbour
    //
    // horizontalEdges:
    //
    //         c=0       c=1       c=2
    // r=0   [  1   ]  [  2   ]  [  0   ]
    // r=1   [  3   ]  [  4   ]  [  0   ]
    // r=2   [  5   ]  [  6   ]  [  0   ]
    //
    // verticalEdges:
    //
    //         c=0       c=1       c=2
    // r=0   [  1   ]  [  2   ]  [  3   ]
    // r=1   [  4   ]  [  5   ]  [  6   ]
    // r=2   [  0   ]  [  0   ]  [  0   ]
    //
    // NOTE: The value in an element means the variable ID, NOT the number of variables
    std::vector<std::vector<int>> horizontalEdges(R, std::vector<int>(C, 0));
    std::vector<std::vector<int>> verticalEdges(R, std::vector<int>(C, 0));

    for (size_t row = 0; row < R; ++row)
    {
        for (size_t col = 0; col < C; ++col)
        {
            if (col + 1 < C)
            {
                horizontalEdges[row][col] = cnf.newVar();
            }

            if (row + 1 < R)
            {
                verticalEdges[row][col] = cnf.newVar();
            }
        }
    }

    auto get_edge_var = [&](int row, int col, Direction dir) -> int {
        // If the indices are out-of-bound then we just return 0
        // sincevariables are 1-based in Cadinal and therefore there is no x_0
        switch (dir)
        {
        case Direction::Up:
            return (row > 0) ? verticalEdges[row - 1][col] : 0;

        case Direction::Left:
            return (col > 0) ? horizontalEdges[row][col - 1] : 0;

        case Direction::Down:
            return (row + 1 < R) ? verticalEdges[row][col] : 0;

        case Direction::Right:
            return (col + 1 < C) ? horizontalEdges[row][col] : 0;
        }
    };

    for (size_t r = 0; r < R; ++r)
    {
        for (size_t c = 0; c < C; ++c)
        {
            const char tile = puzzle[r][c];
            const std::string dirs = GetTileDirections(tile);

            // Get the variables from all four neighbours (if possible) of the current tile
            std::vector<int> edges;
            for (Direction dir : {Direction::Up, Direction::Left, Direction::Down, Direction::Right})
            {
                const int edge = get_edge_var(r, c, dir);

                if (edge != 0)
                {
                    edges.push_back(edge);
                }
            }

            // Check if the tile is an obstruction
            // if so then it does NOT connect to its neighbour
            //   |
            // --#--
            //   |
            if (tile == '#')
            {
                for (int edge : edges)
                {
                    cnf.add({-edge});
                }

                continue;
            }

            // Check if the tile is unknown
            // if so then it can ONLY connect to its horizontal neighbours or vertical neighbours
            if (tile == '.')
            {
                AddExactlyTwo(cnf, edges);
                continue;
            }

            // The current tile is a known tile
            // we then need to translate this condition into SAT clauses
            for (Direction dir : {Direction::Up, Direction::Left, Direction::Down, Direction::Right})
            {
                // Get the variables of its neighbour
                const int edge = get_edge_var(r, c, dir);

                // Check if the current tile needs to be connected to its neighbour
                const bool shouldBeConnected = dirs.find(GetDirectionChar(dir)) != std::string::npos;

                if (edge == 0)
                {
                    // If a neighbouring tile should be connected with the current tile and we cannot find an SAT variable,
                    // that means this puzzle is unsolvable and we need to add a FALSE clause
                    if (shouldBeConnected)
                    {
                        cnf.add({});
                        throw std::runtime_error("Puzzle is unsolvable");
                    }

                    continue;
                }

                // Depends on whether or not should the neighour tile be connected
                // add x_i or ~x_i to the clause
                cnf.add({shouldBeConnected ? edge : -edge});
            }
        }
    }

    // Compute the indicies of tiles that are to be determined
    std::vector<Coordinate> activeTiles;
    std::vector<std::vector<int>> tileIdicies(R, std::vector<int>(C, -1));

    for (size_t r = 0; r < R; ++r)
    {
        for (size_t c = 0; c < C; ++c)
        {
            if (puzzle[r][c] == '#')
            {
                continue;
            }

            tileIdicies[r][c] = activeTiles.size();

            activeTiles.emplace_back(r, c);
        }
    }

    // Create CaDiCaL solver
    CaDiCaL::Solver solver;
    AddCNFToSolver(solver, cnf);
    SATResult result;

    const size_t N = activeTiles.size();
    while (true)
    {
        result = GetSATModel(solver, cnf.vars);

        if (!result.satisfiable)
        {
            throw std::runtime_error("Puzzle is UNSAT: no single closed loop exists");
        }

        // Figure out the adjacency map from all active tiles
        std::vector<std::vector<AdjacentVertex>> adjacency(N);
        for (size_t u = 0; u < N; ++u)
        {
            const auto [r, c] = activeTiles[u];

            for (Direction dir : {Direction::Up, Direction::Left, Direction::Down, Direction::Right})
            {
                const int edge = get_edge_var(r, c, dir);

                if (edge == 0 || !result.model[edge])
                {
                    continue;
                }

                const auto [dr, dc] = directionOffsets[std::to_underlying(dir)];

                const int vr = r + dr;
                const int vc = c + dc;

                if (!is_within(vr, vc))
                {
                    throw std::runtime_error("Selected edge leaves the grid");
                }

                const int v = tileIdicies[vr][vc];

                if (v == -1)
                {
                    throw std::runtime_error("Selected edge connects to ground");
                }

                adjacency[u].push_back({v, edge});
            }
        }

        const ConnectedComponents components = FindConnectedComponents(adjacency);

        // If we have consolidated the graph into a single component, then we have solved the graph
        if (components.size() == 1)
        {
            break;
        }

        // Loop through all components
        for (const auto& component : components)
        {
            std::vector<bool> inComponent(N, false);

            for (int v : component)
            {
                inComponent[v] = true;
            }

            std::vector<int> cutClause;
            for (int u : component)
            {
                for (const auto& adjacent : adjacency[u])
                {
                    const int v = adjacent.vertex;

                    // Make sure we only add SAT variables that are:
                    // (i)  within the component, and
                    // (ii) have not appeared before (we use u < v to achieve that goal)
                    if (inComponent[v] && u < v)
                    {
                        cutClause.push_back(-adjacent.edge);
                    }
                }
            }

            if (cutClause.empty())
            {
                throw std::runtime_error("Invalid cycle without selected edges");
            }

            AddClauseToSolver(solver, cutClause);
        }
    }

    // Reconstructe the board
    Puzzle reconstructedPuzzle {puzzle};
    for (size_t row = 0; row < R; ++row)
    {
        for (size_t col = 0; col < C; ++col)
        {
            if (puzzle[row][col] == '#')
            {
                continue;
            }

            auto is_connected = [&](Direction dir) -> bool {
                const int edge = get_edge_var(row, col, dir);

                return edge != 0 && result.model[edge];
            };

            reconstructedPuzzle[row][col] = GetPipeChar(is_connected(Direction::Up), is_connected(Direction::Left), is_connected(Direction::Down),
                                                    is_connected(Direction::Right));
        }
    }

    // Calculate how much time it takes to print out the board
    uint64_t ret = 0;
    for (size_t row = 0; row < reconstructedPuzzle.size(); ++row)
    {
        for (size_t col = 0; col < reconstructedPuzzle[row].size(); ++col)
        {
            ret += CalculateCost(reconstructedPuzzle[row][col], row, col);
        }
    }

    return ret;
}
