SHELL := cmd.exe
CXX := g++
CXXFLAGS := -std=c++14 -O2 -Wall -Wextra -Iinclude
GUI_LDFLAGS := -mwindows -lgdiplus -lgdi32 -luser32

BIN_DIR := bin

TARGETS := \
	$(BIN_DIR)/problem1_circle_rasterization.exe \
	$(BIN_DIR)/problem2_best_fit_circle.exe \
	$(BIN_DIR)/extra_credit_best_fit_ellipse.exe \
	$(BIN_DIR)/test_algorithms.exe

.PHONY: all clean test

all: $(TARGETS)

$(BIN_DIR):
	@if not exist "$(BIN_DIR)" mkdir "$(BIN_DIR)"

$(BIN_DIR)/problem1_circle_rasterization.exe: src/problem1_main.cpp src/circle_rasterizer.cpp src/grid_window.cpp | $(BIN_DIR)
	$(CXX) $(CXXFLAGS) $^ $(GUI_LDFLAGS) -o $@

$(BIN_DIR)/problem2_best_fit_circle.exe: src/problem2_main.cpp src/circle_fitter.cpp src/linear_algebra.cpp src/grid_window.cpp | $(BIN_DIR)
	$(CXX) $(CXXFLAGS) $^ $(GUI_LDFLAGS) -o $@

$(BIN_DIR)/extra_credit_best_fit_ellipse.exe: src/extra_credit_main.cpp src/ellipse_fitter.cpp src/linear_algebra.cpp src/grid_window.cpp | $(BIN_DIR)
	$(CXX) $(CXXFLAGS) $^ $(GUI_LDFLAGS) -o $@

$(BIN_DIR)/test_algorithms.exe: tests/test_algorithms.cpp src/circle_rasterizer.cpp src/circle_fitter.cpp src/ellipse_fitter.cpp src/linear_algebra.cpp | $(BIN_DIR)
	$(CXX) $(CXXFLAGS) $^ -o $@

test: $(BIN_DIR)/test_algorithms.exe
	$(BIN_DIR)\test_algorithms.exe

clean:
	@if exist "$(BIN_DIR)" rmdir /s /q "$(BIN_DIR)"
