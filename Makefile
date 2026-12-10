CXX ?= c++
CXXFLAGS = -std=c++17 -O2 -Wall -Wextra -Isrc
CORE = src/graph.cpp src/recommend.cpp
HDRS = src/graph.hpp src/recommend.hpp

all: recommend run_tests benchmark

recommend: src/main.cpp $(CORE) $(HDRS)
	$(CXX) $(CXXFLAGS) src/main.cpp $(CORE) -o $@

run_tests: tests/test_main.cpp $(CORE) $(HDRS)
	$(CXX) $(CXXFLAGS) tests/test_main.cpp $(CORE) -o $@

benchmark: bench/benchmark.cpp $(CORE) $(HDRS)
	$(CXX) $(CXXFLAGS) bench/benchmark.cpp $(CORE) -o $@

test: recommend run_tests
	./run_tests
	sh tests/run_cases.sh

bench: benchmark
	mkdir -p my_results
	./benchmark my_results

clean:
	rm -f recommend run_tests benchmark

.PHONY: all test bench clean
