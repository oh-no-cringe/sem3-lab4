CXX ?= c++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra -Wpedantic
THREAD_FLAGS = -pthread

.PHONY: all task1 task2 task3 clean

all: task1 task2 task3

task1: build/task1
task2: build/task2
task3: build/task3

build/task%: src/task%/main.cpp src/common/threads.h
	mkdir -p build
	$(CXX) $(CXXFLAGS) $(THREAD_FLAGS) $(filter %.cpp,$^) -o $@

build/task1: src/task1/race.cpp src/task1/race.h
build/task2: src/task2/count.cpp src/task2/input.cpp src/task2/count.h src/task2/input.h src/task2/product.h
build/task3: src/task3/readers_writers.cpp src/task3/readers_writers.h

clean:
	rm -rf build
