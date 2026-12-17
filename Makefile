CXX = g++
CXXFLAGS = -std=c++17 -O2 -Wall -Wextra

CPPFLAGS = -Iinclude -MMD -MP
objects := $(patsubst src/%.cpp,build/%.o,$(wildcard src/*.cpp))
units := $(patsubst tests/%.cpp,build/test-%,$(wildcard tests/*.cpp))

graybox: $(objects)
	$(CXX) $(CXXFLAGS) $^ -o $@

.PHONY: test FORCE
build/cli.o: FORCE
build/cli.o: CPPFLAGS += -DGRAYBOX_COMMIT=\"$(shell git rev-parse --verify HEAD)\"
build/%.o: src/%.cpp | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -c $< -o $@

build:
	mkdir -p $@

build/test-%: tests/%.cpp $(filter-out build/main.o build/cli.o,$(objects)) | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $< $(filter %.o,$^) -o $@

test: graybox $(units)
	@set -e; for unit in $(units); do echo "$$unit"; ./$$unit; done
	sh tests/cli.sh
	sh tests/golden.sh

-include $(wildcard build/*.d)
