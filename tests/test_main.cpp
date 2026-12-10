// Unit tests, invariant checks and randomised differential tests.
#include <algorithm>
#include <iostream>
#include <random>
#include <set>
#include <sstream>
#include <stdexcept>

#include "graph.hpp"
#include "recommend.hpp"

static int checks = 0, failures = 0;
#define CHECK(cond) do { ++checks; if (!(cond)) { ++failures; \
    std::cerr << "FAIL line " << __LINE__ << ": " #cond "\n"; } } while (0)

using List = std::vector<Candidate>;

// Independent oracle: adjacency matrix, shares no code with the three methods.
static List oracle(const Graph& g, int u) {
    int n = g.size();
    std::vector<std::vector<char>> m(n, std::vector<char>(n, 0));
    for (int a = 0; a < n; ++a)
        for (int b : g.adj[a]) m[a][b] = 1;
    List out;
    for (int mutualWanted = n; mutualWanted >= 1; --mutualWanted)   // ranked order
        for (int v = 0; v < n; ++v) {
            if (v == u || m[u][v]) continue;
            int c = 0;
            for (int w = 0; w < n; ++w) c += (m[u][w] && m[w][v]);
            if (c == mutualWanted) out.push_back({v, c});
        }
    return out;
}

static void checkAll(const Graph& g) {
    ArrayRecommender arr(g);             // reused to catch state left behind
    for (int u = 0; u < g.size(); ++u) {
        List want = oracle(g, u);
        CHECK(bruteForce(g, u) == want);
        CHECK(hashExpansion(g, u) == want);
        CHECK(arr.query(u) == want);

        List top3(want.begin(), want.begin() + std::min<std::size_t>(3, want.size()));
        CHECK(hashExpansion(g, u, 3) == top3);
        CHECK(arr.query(u, 3) == top3);

        std::vector<int> bfs = bfsUnranked(g, u);
        std::set<int> bfsSet(bfs.begin(), bfs.end()), wantSet;
        for (const auto& c : want) wantSet.insert(c.id);
        CHECK(bfsSet.size() == bfs.size());              // no duplicates
        CHECK(bfsSet == wantSet);                        // same candidate set
        for (const auto& c : want) {
            CHECK(c.id != u);
            CHECK(!g.hasEdge(u, c.id));
            CHECK(c.mutual >= 1);
        }
    }
}

template <class F>
static bool throwsError(F f) {
    try { f(); } catch (const std::exception&) { return true; }
    return false;
}

static void parse(const std::string& text) {
    std::istringstream in(text);
    readGraph(in);
}

int main() {
    // Hand-worked example from the design document.
    Graph h = buildGraph(7, {{0,1},{0,2},{1,3},{2,3},{1,4},{2,5},{3,6}});
    CHECK((hashExpansion(h, 0) == List{{3,2},{4,1},{5,1}}));
    checkAll(h);

    // Isolated user and empty graphs.
    Graph iso = buildGraph(3, {{1,2}});
    CHECK(hashExpansion(iso, 0).empty());
    checkAll(iso);
    checkAll(buildGraph(0, {}));
    checkAll(buildGraph(1, {}));

    // Duplicate edges and self-loops must not change counts.
    Graph dup = buildGraph(3, {{0,1},{1,0},{0,1},{1,2},{1,2},{0,0},{2,2}});
    CHECK(dup.edgeCount() == 2);
    CHECK((hashExpansion(dup, 0) == List{{2,1}}));
    checkAll(dup);

    // Hub: every leaf is two hops from every other leaf.
    std::vector<std::pair<int,int>> star;
    for (int i = 1; i <= 50; ++i) star.push_back({0, i});
    Graph s = buildGraph(51, star);
    CHECK(hashExpansion(s, 1).size() == 49);
    CHECK(hashExpansion(s, 0).empty());
    checkAll(s);

    // Disconnected components never recommend across the gap.
    Graph two = buildGraph(6, {{0,1},{1,2},{3,4},{4,5}});
    CHECK((hashExpansion(two, 0) == List{{2,1}}));
    checkAll(two);

    // Complete graph: nobody is left to recommend.
    std::vector<std::pair<int,int>> full;
    for (int i = 0; i < 8; ++i)
        for (int j = i + 1; j < 8; ++j) full.push_back({i, j});
    checkAll(buildGraph(8, full));

    // Invalid inputs must be rejected.
    CHECK(throwsError([] { parse(""); }));
    CHECK(throwsError([] { parse("-1 0"); }));
    CHECK(throwsError([] { parse("3 1\n0 3"); }));
    CHECK(throwsError([] { parse("3 1\n0 -1"); }));
    CHECK(throwsError([] { parse("3 2\n0 1"); }));
    CHECK(throwsError([] { parse("3 1\n0 x"); }));
    CHECK(throwsError([] { parse("3 1\n0 1\n1 2"); }));
    CHECK(throwsError([&] { hashExpansion(h, 7); }));
    CHECK(throwsError([&] { bruteForce(h, -1); }));
    CHECK(throwsError([&] { ArrayRecommender(h).query(99); }));
    CHECK(throwsError([&] { bfsUnranked(h, 99); }));

    // Randomised differential testing with a fixed seed (reproducible).
    std::mt19937 rng(12345);
    const int GRAPHS = 1500;
    for (int t = 0; t < GRAPHS; ++t) {
        int n = 1 + static_cast<int>(rng() % 25);
        int m = static_cast<int>(rng() % (3 * n));
        std::vector<std::pair<int,int>> e;
        for (int i = 0; i < m; ++i)
            e.push_back({static_cast<int>(rng() % n), static_cast<int>(rng() % n)});
        checkAll(buildGraph(n, e));
    }

    std::cout << checks - failures << "/" << checks << " checks passed ("
              << GRAPHS << " random graphs)\n";
    return failures == 0 ? 0 : 1;
}
