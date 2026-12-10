# Graph-Based Recommendation Candidate Finder (DSA 2, C++17)

## What is in here
| Folder / file | Contents |
|---|---|
| `src/` | Graph and recommendation code, command-line program |
| `tests/` | Unit and random tests, input files, expected outputs |
| `bench/` | Benchmark program and graph plotting script |
| `results/` | Raw timings, results table, graphs, machine details |

## How to run on a Mac (VS Code)

**1. Install the compiler (only once).** Open Terminal and run:

    xcode-select --install

If it says the tools are already installed, carry on.

**2. Open the project.** Double-click the zip to unzip it. In VS Code choose
File > Open Folder > `graph-recommender`. Then Terminal > New Terminal.

**3. Build.**

    make

**4. Run the tests.**

    make test

Expected last lines: `385616/385616 checks passed` and `file cases: 27 passed, 0 failed`.

**5. Run the program.**

    ./recommend tests/inputs/01_normal.txt 0

Output:

    candidates 3
    3 2
    4 1
    5 1

Each line is `user-id mutual-count`. The full form is
`./recommend <file> <user> [k] [array|hash|brute|bfs]`, where `k = -1` means all.

    ./recommend tests/inputs/09_ranked_vs_bfs.txt 0 -1 array
    ./recommend tests/inputs/09_ranked_vs_bfs.txt 0 -1 bfs

**6. Try your own graph.** Make `my.txt`: first line `users edges`, then one friendship per line.

**7. Run the benchmarks (under a minute on the test machine).**

    make bench

This writes to `my_results/`, so the submitted `results/` stay unchanged.
To draw the graphs from your run:

    python3 -m venv .venv
    source .venv/bin/activate
    pip install matplotlib
    python3 bench/plot.py my_results

## Without make

    c++ -std=c++17 -O2 -Isrc src/main.cpp src/graph.cpp src/recommend.cpp -o recommend

## If something fails
- `command not found: make` or `c++`: do step 1.
- `No such file or directory`: the terminal is not inside `graph-recommender`.
- `permission denied: ./recommend`: run `make clean` then `make`.

## About the numbers
The timings in `results/` were measured on a MacBook Air (Apple M4); see
`results/environment.txt`. Running the benchmarks again will give slightly different values.
