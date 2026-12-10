// Reproducible experiments. Writes CSV files into the folder given as argv[1].
#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <new>
#include <random>
#include <set>
#include <string>

#include "graph.hpp"
#include "recommend.hpp"

// ---- heap tracking: peak bytes requested through operator new ----
static std::size_t liveBytes = 0, peakBytes = 0;
static const std::size_t HEADER = alignof(std::max_align_t);
void* operator new(std::size_t n) {
    void* p = std::malloc(n + HEADER);
    if (!p) throw std::bad_alloc();
    *static_cast<std::size_t*>(p) = n;
    liveBytes += n;
    if (liveBytes > peakBytes) peakBytes = liveBytes;
    return static_cast<char*>(p) + HEADER;
}
void operator delete(void* p) noexcept {
    if (!p) return;
    void* base = static_cast<char*>(p) - HEADER;
    liveBytes -= *static_cast<std::size_t*>(base);
    std::free(base);
}
void operator delete(void* p, std::size_t) noexcept { operator delete(p); }

using Edges = std::vector<std::pair<int,int>>;
using Rng = std::mt19937_64;
static int pick(Rng& r, int bound) { return static_cast<int>(r() % bound); }

// ---- graph generators (identical output on every compiler) ----
static Edges uniformEdges(int n, int avgDeg, Rng& r) {
    long long m = 1LL * n * avgDeg / 2;
    std::set<std::pair<int,int>> s;
    while (static_cast<long long>(s.size()) < m) {
        int a = pick(r, n), b = pick(r, n);
        if (a != b) s.insert({std::min(a, b), std::max(a, b)});
    }
    return Edges(s.begin(), s.end());
}
// Preferential attachment: a few users become very popular hubs.
static Edges hubEdges(int n, int perNode, Rng& r) {
    Edges e;
    std::vector<int> ends;
    for (int i = 0; i <= perNode; ++i)
        for (int j = 0; j < i; ++j) { e.push_back({i, j}); ends.push_back(i); ends.push_back(j); }
    for (int v = perNode + 1; v < n; ++v) {
        std::set<int> chosen;
        while (static_cast<int>(chosen.size()) < perNode)
            chosen.insert(ends[pick(r, static_cast<int>(ends.size()))]);
        for (int t : chosen) { e.push_back({v, t}); ends.push_back(v); ends.push_back(t); }
    }
    return e;
}
// Communities of 50 users; 90% of edge draws stay inside a community.
static Edges communityEdges(int n, int avgDeg, Rng& r) {
    std::set<std::pair<int,int>> s;
    long long m = 1LL * n * avgDeg / 2;
    while (static_cast<long long>(s.size()) < m) {
        int a = pick(r, n);
        int b = (pick(r, 10) < 9) ? (a / 50) * 50 + pick(r, 50) : pick(r, n);
        if (b < n && a != b) s.insert({std::min(a, b), std::max(a, b)});
    }
    return Edges(s.begin(), s.end());
}

static volatile long long sink = 0;      // stops the optimiser removing work
static const int REPEATS = 7;

static double nowMs() {
    using namespace std::chrono;
    return duration<double, std::milli>(steady_clock::now().time_since_epoch()).count();
}

static std::ofstream raw, summary;

template <class F>
static void measure(const std::string& experiment, const std::string& method, const Graph& g,
                    int param, const std::vector<int>& users, F query, bool correct) {
    for (int u : users) sink = sink + static_cast<long long>(query(u));   // warm-up
    std::vector<double> times;
    for (int rep = 0; rep < REPEATS; ++rep) {
        double start = nowMs();
        for (int u : users) sink = sink + static_cast<long long>(query(u));
        double perQuery = (nowMs() - start) / users.size();
        times.push_back(perQuery);
        raw << experiment << ',' << method << ',' << g.size() << ',' << g.edgeCount() << ','
            << param << ',' << rep + 1 << ',' << perQuery << '\n';
    }
    std::size_t worst = 0;
    double candidates = 0, work = 0;
    for (int u : users) {
        std::size_t before = liveBytes;
        peakBytes = liveBytes;
        std::size_t c = query(u);
        worst = std::max(worst, peakBytes - before);
        candidates += c;
        work += expansionWork(g, u);
    }
    std::sort(times.begin(), times.end());
    summary << experiment << ',' << method << ',' << g.size() << ',' << g.edgeCount() << ','
            << param << ',' << times[REPEATS / 2] << ',' << times.front() << ',' << times.back()
            << ',' << worst / 1024.0 << ',' << candidates / users.size() << ','
            << work / users.size() << ',' << (correct ? "PASS" : "FAIL") << '\n';
}

// Runs all methods on one graph. Correctness: outputs must match brute force
// when it is run, otherwise hash and array must match each other.
static void compare(const std::string& experiment, const Graph& g, int param,
                    const std::vector<int>& users, bool runBrute) {
    ArrayRecommender arr(g);
    bool okHash = true, okArr = true, okBfs = true;
    for (int u : users) {
        auto ref = runBrute ? bruteForce(g, u) : hashExpansion(g, u);
        okHash = okHash && hashExpansion(g, u) == ref;
        okArr = okArr && arr.query(u) == ref;
        auto ids = bfsUnranked(g, u);
        std::set<int> a(ids.begin(), ids.end()), b;
        for (const auto& c : ref) b.insert(c.id);
        okBfs = okBfs && a == b && ids.size() == a.size();
    }
    if (runBrute)
        measure(experiment, "brute", g, param, users,
                [&](int u) { return bruteForce(g, u).size(); }, true);
    measure(experiment, "hash", g, param, users,
            [&](int u) { return hashExpansion(g, u).size(); }, okHash);
    measure(experiment, "array", g, param, users,
            [&](int u) { return arr.query(u).size(); }, okArr);
    measure(experiment, "bfs_unranked", g, param, users,
            [&](int u) { return bfsUnranked(g, u).size(); }, okBfs);
}

static std::vector<int> sampleUsers(int n, int count, Rng& r) {
    std::vector<int> u;
    for (int i = 0; i < count; ++i) u.push_back(pick(r, n));
    return u;
}

static double jaccard(const std::vector<int>& a, const std::vector<int>& b) {
    std::set<int> x(a.begin(), a.end()), y(b.begin(), b.end());
    int common = 0;
    for (int v : x) common += static_cast<int>(y.count(v));
    int all = static_cast<int>(x.size() + y.size()) - common;
    return all == 0 ? 1.0 : static_cast<double>(common) / all;
}
static std::vector<int> topIds(ArrayRecommender& r, int u) {
    std::vector<int> ids;
    for (const auto& c : r.query(u, 10)) ids.push_back(c.id);
    return ids;
}

// Stability: remove 5% of edges at random and see how much the top 10 changes.
static void stability(std::ofstream& out, const std::string& kind, int n, int deg, const Edges& edges) {
    Rng r(1000 + deg);
    Edges kept;
    for (const auto& e : edges)
        if (pick(r, 100) >= 5) kept.push_back(e);
    Graph a = buildGraph(n, edges), b = buildGraph(n, kept);
    ArrayRecommender ra(a), rb(b);
    double ranked = 0, unranked = 0, tied = 0;
    const int Q = 300;
    for (int u : sampleUsers(n, Q, r)) {
        ranked += jaccard(topIds(ra, u), topIds(rb, u));
        unranked += jaccard(bfsUnranked(a, u, 10), bfsUnranked(b, u, 10));
        auto all = ra.query(u);
        if (all.size() > 10 && all[9].mutual == all[10].mutual) tied += 1;
    }
    out << kind << ',' << n << ',' << deg << ',' << ranked / Q << ',' << unranked / Q
        << ',' << tied / Q << '\n';
}

// Hide one existing friendship and check whether the friend returns in the top 10.
static void holdout(std::ofstream& out, const std::string& kind, int n, const Edges& edges) {
    Rng r(77);
    int ranked = 0, unranked = 0;
    const int TRIALS = 200;
    Graph full = buildGraph(n, edges);
    for (int t = 0; t < TRIALS; ++t) {
        auto hidden = edges[pick(r, static_cast<int>(edges.size()))];
        int u = hidden.first, v = hidden.second;
        Graph g = full;
        g.adj[u].erase(std::find(g.adj[u].begin(), g.adj[u].end(), v));
        g.adj[v].erase(std::find(g.adj[v].begin(), g.adj[v].end(), u));
        for (const auto& c : hashExpansion(g, u, 10)) ranked += (c.id == v);
        for (int c : bfsUnranked(g, u, 10)) unranked += (c == v);
    }
    out << kind << ',' << TRIALS << ',' << 1.0 * ranked / TRIALS << ','
        << 1.0 * unranked / TRIALS << '\n';
}

int main(int argc, char** argv) {
    std::string dir = argc > 1 ? argv[1] : "results";
    raw.open(dir + "/raw_timings.csv");
    summary.open(dir + "/summary.csv");
    std::ofstream stab(dir + "/stability.csv"), hold(dir + "/holdout.csv"),
                  build(dir + "/build_times.csv");
    if (!raw || !summary || !stab || !hold || !build) {
        std::cerr << "cannot write into folder: " << dir << "\n";
        return 1;
    }
    raw << "experiment,method,n,edges,param,run,ms_per_query\n";
    summary << "experiment,method,n,edges,param,median_ms,min_ms,max_ms,peak_kib,"
               "avg_candidates,avg_expansion_work,status\n";
    stab << "graph,n,avg_degree,ranked_top10_jaccard,unranked_top10_jaccard,tie_at_cutoff\n";
    hold << "graph,trials,ranked_hit_at_10,unranked_hit_at_10\n";
    build << "n,avg_degree,median_build_ms\n";

    std::cout << "size sweep..." << std::endl;
    for (int n : {1000, 2000, 4000, 8000, 16000, 32000, 64000}) {
        Rng r(42 + n);
        Edges e = uniformEdges(n, 20, r);
        std::vector<double> t;
        for (int i = 0; i < REPEATS; ++i) {
            double s = nowMs();
            Graph tmp = buildGraph(n, e);
            t.push_back(nowMs() - s);
            sink = sink + tmp.edgeCount();
        }
        std::sort(t.begin(), t.end());
        build << n << ",20," << t[REPEATS / 2] << '\n';
        Graph g = buildGraph(n, e);
        compare("size", g, n, sampleUsers(n, 50, r), n <= 16000);
    }

    std::cout << "density sweep..." << std::endl;
    for (int d : {5, 10, 20, 40, 80, 160, 320}) {
        Rng r(500 + d);
        Edges e = uniformEdges(5000, d, r);
        Graph g = buildGraph(5000, e);
        compare("density", g, d, sampleUsers(5000, 50, r), d <= 80);
        stability(stab, "uniform", 5000, d, e);
    }

    std::cout << "special inputs..." << std::endl;
    {   // Stress: user 0 knows 200 hubs, each hub knows the same 2000 people.
        Edges e;
        for (int h = 1; h <= 200; ++h) {
            e.push_back({0, h});
            for (int x = 201; x < 2201; ++x) e.push_back({h, x});
        }
        Graph g = buildGraph(2201, e);
        compare("stress_overlap", g, 200, {0}, true);
    }
    {   // Favours brute force: user 0 sits in a 1000-clique, one outsider.
        Edges e;
        for (int i = 0; i <= 1000; ++i)
            for (int j = i + 1; j <= 1000; ++j) e.push_back({i, j});
        e.push_back({1, 1001});
        Graph g = buildGraph(1002, e);
        compare("favours_brute", g, 1000, {0}, true);
    }
    {
        Rng r(9);
        Edges e = hubEdges(10000, 10, r);
        Graph g = buildGraph(10000, e);
        compare("hub_graph", g, 20, sampleUsers(10000, 50, r), true);
        stability(stab, "hub", 10000, 20, e);
        holdout(hold, "hub", 10000, e);
    }
    {
        Rng r(11);
        Edges u = uniformEdges(5000, 20, r);
        holdout(hold, "uniform", 5000, u);
        Edges c = communityEdges(5000, 20, r);
        holdout(hold, "community", 5000, c);
    }
    std::cout << "done. results written to " << dir << "/" << std::endl;
    return 0;
}
