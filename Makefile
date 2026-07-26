# ────────────────────────────────────────────────────────────
# Makefile  –  QueryCraft Buffer Manager
# ────────────────────────────────────────────────────────────

CXX      := g++
STD      := -std=c++17
WARNINGS := -Wall -Wextra -Wpedantic
INCLUDES := -Iinclude
CXXFLAGS := $(STD) $(WARNINGS) $(INCLUDES)

SRC_DIR  := src
BUILD    := build
TARGET   := $(BUILD)/buffer_manager

SOURCES  := $(SRC_DIR)/BufferManager.cpp \
            $(SRC_DIR)/ReplacementPolicies.cpp \
            $(SRC_DIR)/TableStore.cpp \
            $(SRC_DIR)/QueryExecutor.cpp \
            $(SRC_DIR)/main.cpp
OBJECTS  := $(patsubst $(SRC_DIR)/%.cpp, $(BUILD)/%.o, $(SOURCES))

SQLITE_DIR  := sqlite_baseline
SQLITE_SRC  := $(SQLITE_DIR)/sqlite_runner.c
SQLITE_AMAL := $(SQLITE_DIR)/sqlite3.c
SQLITE_HDR  := $(SQLITE_DIR)/sqlite3.h
SQLITE_BIN  := $(BUILD)/sqlite_runner

# ── Default target ───────────────────────────────────────────
.PHONY: all
all: release

# ── Release ──────────────────────────────────────────────────
.PHONY: release
release: CXXFLAGS += -O2 -DNDEBUG
release: $(TARGET)
	@echo "✓ Release build: $(TARGET)"

# ── Debug ────────────────────────────────────────────────────
.PHONY: debug
debug: CXXFLAGS += -O0 -g -fsanitize=address,undefined -DDEBUG
debug: $(TARGET)
	@echo "✓ Debug build:   $(TARGET)"

# ── Link ─────────────────────────────────────────────────────
$(TARGET): $(OBJECTS) | $(BUILD)
	$(CXX) $(CXXFLAGS) $^ -o $@

# ── Compile objects ──────────────────────────────────────────
$(BUILD)/%.o: $(SRC_DIR)/%.cpp | $(BUILD)
	$(CXX) $(CXXFLAGS) -c $< -o $@

# ── Download SQLite amalgamation via Python (no unzip/curl needed) ──
$(SQLITE_HDR) $(SQLITE_AMAL):
	python3 scripts/download_sqlite.py

# ── SQLite baseline ──────────────────────────────────────────
.PHONY: sqlite
sqlite: $(SQLITE_BIN)
	@echo "✓ SQLite runner: $(SQLITE_BIN)"

$(SQLITE_BIN): $(SQLITE_AMAL) $(SQLITE_HDR) $(SQLITE_SRC) | $(BUILD)
	gcc -O2 -I$(SQLITE_DIR) $(SQLITE_AMAL) $(SQLITE_SRC) -o $@ -lpthread -ldl -lm
	@echo "✓ Compiled with bundled SQLite (no system lib needed)"

# ── Directories ──────────────────────────────────────────────
$(BUILD):
	mkdir -p $(BUILD)

data/workloads data/results:
	mkdir -p $@

# ── Full benchmark pipeline ──────────────────────────────────
.PHONY: bench
bench: release data/workloads data/results
	python3 scripts/generate_workload.py --pattern zipf
	$(TARGET) data/workloads/workload.csv data/results/benchmark_results.csv

# ── Dashboard ────────────────────────────────────────────────
.PHONY: dashboard
dashboard:
	cd dashboard && pip install -r requirements.txt -q && streamlit run app.py

# ── Clean ────────────────────────────────────────────────────
.PHONY: clean
clean:
	rm -rf $(BUILD)
	@echo "✓ Cleaned build artefacts."

.PHONY: clean-data
clean-data:
	rm -f data/results/*.csv data/workloads/*.csv
	@echo "✓ Cleaned data files."

.PHONY: clean-sqlite
clean-sqlite:
	rm -f $(SQLITE_DIR)/sqlite3.h $(SQLITE_DIR)/sqlite3.c
	@echo "✓ Removed SQLite amalgamation."

# ── Help ─────────────────────────────────────────────────────
.PHONY: help
help:
	@echo "  make release      Build optimised binary (default)"
	@echo "  make debug        Build with AddressSanitizer"
	@echo "  make sqlite       Auto-download SQLite + compile runner"
	@echo "  make bench        Generate workload + run benchmark"
	@echo "  make dashboard    Install deps + launch Streamlit UI"
	@echo "  make clean        Remove build artefacts"
	@echo "  make clean-sqlite Remove downloaded SQLite amalgamation"