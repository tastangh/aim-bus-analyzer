CXX := g++
CXXFLAGS := -std=c++17 -O2 -Wall -Wextra -Wpedantic -Iinclude

BUILD_DIR := build
BIN := $(BUILD_DIR)/aim_bus_analyzer_cli
TEST_BIN := $(BUILD_DIR)/test_mil1553_protocol

.PHONY: all test clean

all: $(BIN)

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(BIN): src/protocol/protocol.cpp src/protocol/bus_analyzer_cli.cpp include/mil1553/protocol.hpp | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) src/protocol/protocol.cpp src/protocol/bus_analyzer_cli.cpp -o $(BIN)

$(TEST_BIN): src/protocol/protocol.cpp tests/test_mil1553_protocol.cpp include/mil1553/protocol.hpp | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) src/protocol/protocol.cpp tests/test_mil1553_protocol.cpp -o $(TEST_BIN)

test: $(TEST_BIN)
	./$(TEST_BIN)

clean:
	rm -rf $(BUILD_DIR)
