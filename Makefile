CXX = g++
CXXFLAGS = -std=c++17 -O2 -Wall -Wextra

# Re-stamp the binary even when a commit changes no source files.
.PHONY: graybox test
graybox:
	$(CXX) $(CXXFLAGS) -Iinclude -DGRAYBOX_COMMIT=\"$(shell git rev-parse --verify HEAD)\" src/*.cpp -o $@

test: graybox
	sh tests/cli.sh
