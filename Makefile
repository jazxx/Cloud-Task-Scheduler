CXX ?= g++
CPPFLAGS ?= -Iinclude
CXXFLAGS ?= -std=c++17 -Wall -Wextra -Wpedantic -O2
LDFLAGS ?=

APP := cloud_scheduler
BUILD_DIR := build

APP_SOURCES := \
	src/main.cpp \
	src/input.cpp \
	src/graph.cpp \
	src/scheduler.cpp \
	src/evaluation.cpp \
	src/output.cpp

INPUT_GRAPH_TEST_SOURCES := \
	tests/input_graph_tests.cpp \
	src/input.cpp \
	src/graph.cpp \
	src/evaluation.cpp

SCHEDULER_TEST_SOURCES := \
	tests/scheduler_tests.cpp \
	src/scheduler.cpp

BENCHMARK_SOURCES := \
	tools/scheduling_benchmark.cpp \
	src/scheduler.cpp \
	src/evaluation.cpp

.PHONY: all help test test-input-graph test-scheduler test-cli benchmark sanitize clean

all: $(APP)

help:
	@echo "Targets:"
	@echo "  all               Build the command-line application"
	@echo "  test              Run all component tests"
	@echo "  test-input-graph  Run input, graph, and evaluator tests"
	@echo "  test-scheduler    Run FIFO and priority scheduler tests"
	@echo "  test-cli          Run complete command-line integration tests"
	@echo "  benchmark         Build and run the comparison benchmark"
	@echo "  sanitize          Clean, rebuild, and test with ASan/UBSan"
	@echo "  clean             Remove generated build products"

$(APP): $(APP_SOURCES) | $(BUILD_DIR)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(APP_SOURCES) $(LDFLAGS) -o $@

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(BUILD_DIR)/input_graph_tests: $(INPUT_GRAPH_TEST_SOURCES) | $(BUILD_DIR)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(INPUT_GRAPH_TEST_SOURCES) $(LDFLAGS) -o $@

$(BUILD_DIR)/scheduler_tests: $(SCHEDULER_TEST_SOURCES) | $(BUILD_DIR)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(SCHEDULER_TEST_SOURCES) $(LDFLAGS) -o $@

$(BUILD_DIR)/scheduler_benchmark: $(BENCHMARK_SOURCES) | $(BUILD_DIR)
	$(CXX) $(CPPFLAGS) -DUSE_SHARED_EVALUATOR $(CXXFLAGS) $(BENCHMARK_SOURCES) $(LDFLAGS) -o $@

test-input-graph: $(BUILD_DIR)/input_graph_tests
	./$(BUILD_DIR)/input_graph_tests

test-scheduler: $(BUILD_DIR)/scheduler_tests
	./$(BUILD_DIR)/scheduler_tests

test-cli: $(APP)
	sh tests/cli_integration_test.sh

test: test-input-graph test-scheduler test-cli

benchmark: $(BUILD_DIR)/scheduler_benchmark
	./$(BUILD_DIR)/scheduler_benchmark

sanitize: CXXFLAGS := -std=c++17 -Wall -Wextra -Wpedantic -O1 -g \
	-fsanitize=address,undefined -fno-omit-frame-pointer
sanitize: LDFLAGS := -fsanitize=address,undefined
sanitize: clean all test

clean:
	rm -rf $(BUILD_DIR) $(APP)
