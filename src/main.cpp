// Command-line front end. All input/output lives here, not in the algorithms.
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

#include "graph.hpp"
#include "recommend.hpp"

static int parseInt(const std::string& s) {
    std::size_t used = 0;
    int value = std::stoi(s, &used);
    if (used != s.size()) throw std::invalid_argument("not a whole number: " + s);
    return value;
}

int main(int argc, char** argv) {
    if (argc < 3 || argc > 5) {
        std::cerr << "usage: recommend <graph-file> <user> [k] [array|hash|brute|bfs]\n";
        return 2;
    }
    try {
        std::ifstream in(argv[1]);
        if (!in) throw std::runtime_error(std::string("cannot open ") + argv[1]);
        Graph g = readGraph(in);
        int u = parseInt(argv[2]);
        int k = argc > 3 ? parseInt(argv[3]) : -1;
        std::string method = argc > 4 ? argv[4] : "array";

        if (method == "bfs") {
            auto ids = bfsUnranked(g, u, k);
            std::cout << "candidates " << ids.size() << "\n";
            for (int v : ids) std::cout << v << "\n";
            return 0;
        }
        std::vector<Candidate> result;
        if (method == "array") result = ArrayRecommender(g).query(u, k);
        else if (method == "hash") result = hashExpansion(g, u, k);
        else if (method == "brute") result = bruteForce(g, u, k);
        else throw std::invalid_argument("unknown method: " + method);

        std::cout << "candidates " << result.size() << "\n";
        for (const auto& c : result) std::cout << c.id << " " << c.mutual << "\n";
    } catch (const std::exception& e) {
        std::cerr << "error: " << e.what() << "\n";
        return 1;
    }
    return 0;
}
