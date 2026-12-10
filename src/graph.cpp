#include "graph.hpp"

#include <algorithm>
#include <stdexcept>
#include <string>

long long Graph::edgeCount() const {
    long long total = 0;
    for (const auto& list : adj) total += static_cast<long long>(list.size());
    return total / 2;                    // every edge is stored twice
}

bool Graph::hasEdge(int u, int v) const {
    return std::binary_search(adj[u].begin(), adj[u].end(), v);
}

Graph buildGraph(int n, const std::vector<std::pair<int, int>>& edges) {
    if (n < 0) throw std::invalid_argument("number of users cannot be negative");
    Graph g;
    g.adj.resize(n);
    for (const auto& e : edges) {
        int u = e.first, v = e.second;
        if (u < 0 || u >= n || v < 0 || v >= n)
            throw std::invalid_argument("edge uses a user id outside 0..n-1");
        if (u == v) continue;            // self-loop
        g.adj[u].push_back(v);
        g.adj[v].push_back(u);
    }
    for (auto& list : g.adj) {           // remove duplicate edges
        std::sort(list.begin(), list.end());
        list.erase(std::unique(list.begin(), list.end()), list.end());
    }
    return g;
}

Graph readGraph(std::istream& in) {
    const long long LIMIT = 5000000;     // guards against absurd allocations
    long long n = 0, m = 0;
    if (!(in >> n >> m)) throw std::invalid_argument("first line must be: n m");
    if (n < 0 || m < 0 || n > LIMIT || m > 10 * LIMIT)
        throw std::invalid_argument("n or m is out of the allowed range");
    std::vector<std::pair<int, int>> edges;
    for (long long i = 0; i < m; ++i) {
        long long u = 0, v = 0;
        if (!(in >> u >> v))
            throw std::invalid_argument("missing or non-numeric edge on edge line " + std::to_string(i + 1));
        if (u < 0 || u >= n || v < 0 || v >= n)
            throw std::invalid_argument("edge uses a user id outside 0..n-1");
        edges.emplace_back(static_cast<int>(u), static_cast<int>(v));
    }
    std::string extra;
    if (in >> extra) throw std::invalid_argument("extra data after the last edge");
    return buildGraph(static_cast<int>(n), edges);
}
