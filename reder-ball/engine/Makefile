# REDER BALL — engine build (desktop tests / static lib for NDK)
CXX      ?= g++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra -Iinclude
SRC      := $(wildcard src/*.cpp)
OBJ      := $(SRC:src/%.cpp=build/%.o)

.PHONY: all test lib clean
all: test

build:
	@mkdir -p build

build/%.o: src/%.cpp | build
	$(CXX) $(CXXFLAGS) -c $< -o $@

build/librederball.a: $(OBJ)
	ar rcs $@ $^

lib: build/librederball.a

build/test_sim: tests/test_sim.cpp build/librederball.a
	$(CXX) $(CXXFLAGS) $< -Lbuild -lrederball -o $@

test: build/test_sim
	./build/test_sim

clean:
	rm -rf build
