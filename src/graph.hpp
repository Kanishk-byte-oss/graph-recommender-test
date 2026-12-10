#pragma once
#include <istream>
#include <utility>
#include <vector>

// Undirected simple graph stored as an adjacency list.
// Users are numbered 0 .. n-1.
struct Graph {
    std::vector<std::vector<int>> adj;   // each list is sorted and duplicate-free

    int size() const { return static_cast<int>(adj.size()); }
    int degree(int u) const { return static_cast<int>(adj[u].size()); }
    long long edgeCount() const;
    bool hasEdge(int u, int v) const;    // O(log deg(u))
};

// Builds a clean graph: self-loops dropped, duplicate edges merged.
// Throws std::invalid_argument for a negative n or an out-of-range user id.
Graph buildGraph(int n, const std::vector<std::pair<int, int>>& edges);

// Input format: "n m" followed by m lines "u v". Throws on malformed input.
Graph readGraph(std::istream& in);
