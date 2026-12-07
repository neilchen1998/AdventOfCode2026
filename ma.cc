#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <cmath>
#include <iomanip>

using namespace std;

// Solves a 3x3 linear system using Cramer's rule:
// a*r_i + b*c_i + c = val_i  for i = 0, 1, 2
bool solveLinear3x3(const vector<pair<double, double>>& rc, const vector<double>& vals, double& A, double& B, double& C) {
    auto det = [](double a1, double b1, double c1,
                  double a2, double b2, double c2,
                  double a3, double b3, double c3) {
        return a1 * (b2 * c3 - b3 * c2)
             - b1 * (a2 * c3 - a3 * c2)
             + c1 * (a2 * b3 - a3 * b2);
    };

    double D = det(rc[0].first, rc[0].second, 1.0,
                   rc[1].first, rc[1].second, 1.0,
                   rc[2].first, rc[2].second, 1.0);

    if (abs(D) < 1e-9) return false;

    double Da = det(vals[0], rc[0].second, 1.0,
                    vals[1], rc[1].second, 1.0,
                    vals[2], rc[2].second, 1.0);

    double Db = det(rc[0].first, vals[0], 1.0,
                    rc[1].first, vals[1], 1.0,
                    rc[2].first, vals[2], 1.0);

    double Dc = det(rc[0].first, rc[0].second, vals[0],
                    rc[1].first, rc[1].second, vals[1],
                    rc[2].first, rc[2].second, vals[2]);

    A = Da / D;
    B = Db / D;
    C = Dc / D;
    return true;
}

int main() {
    ifstream infile("day6/input/day06.txt");
    if (!infile) {
        cerr << "Error: Could not open input.txt\n";
        return 1;
    }

    unordered_map<int, unordered_set<int>> adj;
    string line;
    while (getline(infile, line)) {
        if (line.empty()) continue;
        size_t dash = line.find('-');
        int u = stoi(line.substr(0, dash));
        stringstream ss(line.substr(dash + 1));
        string token;
        while (getline(ss, token, ',')) {
            int v = stoi(token);
            adj[u].insert(v);
            adj[v].insert(u);
        }
    }

    int total_nodes = adj.size();
    int N = static_cast<int>(round(sqrt(total_nodes)));
    if (N * N != total_nodes) {
        cerr << "Error: Total nodes (" << total_nodes << ") is not a perfect square.\n";
        return 1;
    }

    // 1. Find any corner node (degree 2) to serve as grid[0][0]
    int start_corner = -1;
    for (const auto& [node, neighbors] : adj) {
        if (neighbors.size() == 2) {
            start_corner = node;
            break;
        }
    }

    vector<vector<int>> grid(N, vector<int>(N, -1));
    unordered_set<int> visited;

    grid[0][0] = start_corner;
    visited.insert(start_corner);

    // Pick one neighbor of the corner to establish row 0 direction
    int next_node = *adj[start_corner].begin();
    grid[0][1] = next_node;
    visited.insert(next_node);

    // Fill the rest of row 0 (boundary nodes have degree 3, ending at degree 2)
    for (int c = 2; c < N; ++c) {
        int prev = grid[0][c - 1];
        for (int nbr : adj[prev]) {
            if (!visited.count(nbr) && (adj[nbr].size() == 3 || adj[nbr].size() == 2)) {
                grid[0][c] = nbr;
                visited.insert(nbr);
                break;
            }
        }
    }

    // Fill rows 1 through N-1: each cell (r, c) is the unique unvisited neighbor of (r-1, c)
    for (int r = 1; r < N; ++r) {
        for (int c = 0; c < N; ++c) {
            int above = grid[r - 1][c];
            for (int nbr : adj[above]) {
                if (!visited.count(nbr)) {
                    grid[r][c] = nbr;
                    visited.insert(nbr);
                    break;
                }
            }
        }
    }

    // Record (r, c) coordinates for every light ID
    unordered_map<int, pair<int, int>> pos;
    for (int r = 0; r < N; ++r) {
        for (int c = 0; c < N; ++c) {
            pos[grid[r][c]] = {r, c};
        }
    }

    // 2. Solve affine transformation using lights 1, 2, and 3
    vector<pair<double, double>> rc = {
        {static_cast<double>(pos[1].first), static_cast<double>(pos[1].second)},
        {static_cast<double>(pos[2].first), static_cast<double>(pos[2].second)},
        {static_cast<double>(pos[3].first), static_cast<double>(pos[3].second)}
    };

    // Target coordinates for lights 1, 2, 3 from the puzzle prompt
    vector<double> target_x = {47.0, 29.0, 56.0};
    vector<double> target_y = {30.0, 59.0, 35.0};

    double A, B, C, D, E, F;
    if (!solveLinear3x3(rc, target_x, A, B, C) || !solveLinear3x3(rc, target_y, D, E, F)) {
        cerr << "Error: Collinear reference points, cannot solve uniquely.\n";
        return 1;
    }

    // 3. Compute coordinates for light ID 2026
    auto [r2026, c2026] = pos[2026];
    long long ans_x = llround(A * r2026 + B * c2026 + C);
    long long ans_y = llround(D * r2026 + E * c2026 + F);

    cout << ans_x << "," << ans_y << "\n";
    return 0;
}
