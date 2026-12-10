#pragma once
#include <vector>
#include "graph.hpp"

struct Candidate {
    int id;
    int mutual;                          // number of mutual connections
    bool operator==(const Candidate& o) const { return id == o.id && mutual == o.mutual; }
};

// Ranking rule: more mutual connections first, then smaller id.
inline bool better(const Candidate& a, const Candidate& b) {
    return a.mutual != b.mutual ? a.mutual > b.mutual : a.id < b.id;
}

// All functions throw std::out_of_range for an invalid user id.
// k < 0 means "return every candidate".

// Baseline: test every user and count common friends by nested loops.
std::vector<Candidate> bruteForce(const Graph& g, int u, int k = -1);

// Primary: expand neighbours of neighbours, count in a hash map.
std::vector<Candidate> hashExpansion(const Graph& g, int u, int k = -1);

// Optimised: same expansion, counts kept in a reusable array.
class ArrayRecommender {
public:
    explicit ArrayRecommender(const Graph& g);
    std::vector<Candidate> query(int u, int k = -1);
private:
    const Graph& g_;
    std::vector<int> count_;             // all zero between queries
    std::vector<char> excluded_;         // all zero between queries
    std::vector<int> touched_;
};

// Unranked baseline: BFS to depth 2, ids returned in discovery order.
std::vector<int> bfsUnranked(const Graph& g, int u, int k = -1);

// Number of adjacency entries the expansion scans: sum of deg(w), w in N(u).
long long expansionWork(const Graph& g, int u);
