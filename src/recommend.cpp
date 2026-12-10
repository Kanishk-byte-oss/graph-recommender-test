#include "recommend.hpp"

#include <algorithm>
#include <queue>
#include <stdexcept>
#include <unordered_map>

namespace {

void checkUser(const Graph& g, int u) {
    if (u < 0 || u >= g.size()) throw std::out_of_range("user id outside 0..n-1");
}

// Sorts only as much as needed: O(C log C) for all, O(C log k) for top-k.
void rankTopK(std::vector<Candidate>& c, int k) {
    if (k >= 0 && k < static_cast<int>(c.size())) {
        std::partial_sort(c.begin(), c.begin() + k, c.end(), better);
        c.resize(k);
    } else {
        std::sort(c.begin(), c.end(), better);
    }
}

}  // namespace

std::vector<Candidate> bruteForce(const Graph& g, int u, int k) {
    checkUser(g, u);
    std::vector<Candidate> out;
    for (int v = 0; v < g.size(); ++v) {
        if (v == u || g.hasEdge(u, v)) continue;
        int mutual = 0;
        for (int a : g.adj[u])
            for (int b : g.adj[v])
                if (a == b) { ++mutual; break; }
        if (mutual > 0) out.push_back({v, mutual});
    }
    rankTopK(out, k);
    return out;
}

std::vector<Candidate> hashExpansion(const Graph& g, int u, int k) {
    checkUser(g, u);
    std::unordered_map<int, int> count;
    for (int w : g.adj[u])
        for (int v : g.adj[w])
            ++count[v];
    count.erase(u);                              // never recommend yourself
    for (int w : g.adj[u]) count.erase(w);       // nor an existing connection
    std::vector<Candidate> out;
    out.reserve(count.size());
    for (const auto& kv : count) out.push_back({kv.first, kv.second});
    rankTopK(out, k);
    return out;
}

ArrayRecommender::ArrayRecommender(const Graph& g)
    : g_(g), count_(g.size(), 0), excluded_(g.size(), 0) {}

std::vector<Candidate> ArrayRecommender::query(int u, int k) {
    checkUser(g_, u);
    excluded_[u] = 1;
    for (int w : g_.adj[u]) excluded_[w] = 1;

    touched_.clear();
    for (int w : g_.adj[u])
        for (int v : g_.adj[w]) {
            if (excluded_[v]) continue;
            if (count_[v]++ == 0) touched_.push_back(v);   // first visit
        }

    std::vector<Candidate> out;
    out.reserve(touched_.size());
    for (int v : touched_) {
        out.push_back({v, count_[v]});
        count_[v] = 0;                           // reset only what was used
    }
    excluded_[u] = 0;
    for (int w : g_.adj[u]) excluded_[w] = 0;
    rankTopK(out, k);
    return out;
}

std::vector<int> bfsUnranked(const Graph& g, int u, int k) {
    checkUser(g, u);
    std::vector<int> dist(g.size(), -1), out;
    std::queue<int> q;
    dist[u] = 0;
    q.push(u);
    while (!q.empty()) {
        int x = q.front();
        q.pop();
        if (dist[x] == 2) continue;              // do not go past two hops
        for (int y : g.adj[x]) {
            if (dist[y] != -1) continue;         // already seen: deduplicated
            dist[y] = dist[x] + 1;
            if (dist[y] == 2) {
                if (k >= 0 && static_cast<int>(out.size()) >= k) return out;
                out.push_back(y);
            }
            q.push(y);
        }
    }
    return out;
}

long long expansionWork(const Graph& g, int u) {
    checkUser(g, u);
    long long s = 0;
    for (int w : g.adj[u]) s += g.degree(w);
    return s;
}
