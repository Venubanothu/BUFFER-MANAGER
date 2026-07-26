#!/usr/bin/env bash
# ────────────────────────────────────────────────────────────
# build.sh  –  Compile the QueryCraft Buffer Manager engine
# Usage:
#   ./scripts/build.sh          # Release build
#   ./scripts/build.sh debug    # Debug build  (ASAN + verbose)
#   ./scripts/build.sh clean    # Remove build artefacts
# ────────────────────────────────────────────────────────────
set -euo pipefail

PROJECT_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD_DIR="${PROJECT_ROOT}/build"
BIN="${BUILD_DIR}/buffer_manager"

CXX="${CXX:-g++}"
STD="-std=c++17"
INCLUDES="-I${PROJECT_ROOT}/include"
SOURCES=(
    "${PROJECT_ROOT}/src/BufferManager.cpp"
    "${PROJECT_ROOT}/src/ReplacementPolicies.cpp"
    "${PROJECT_ROOT}/src/main.cpp"
)
RELEASE_FLAGS="-O2 -DNDEBUG"
DEBUG_FLAGS="-O0 -g -fsanitize=address,undefined -DDEBUG"
WARNINGS="-Wall -Wextra -Wpedantic"

# ── Subcommand: clean ────────────────────────────────────────
if [[ "${1:-}" == "clean" ]]; then
    echo "Removing ${BUILD_DIR} ..."
    rm -rf "${BUILD_DIR}"
    echo "✓ Clean complete."
    exit 0
fi

# ── Choose build mode ────────────────────────────────────────
if [[ "${1:-}" == "debug" ]]; then
    FLAGS="${DEBUG_FLAGS}"
    echo "Building in DEBUG mode (ASan + UBSan enabled) ..."
else
    FLAGS="${RELEASE_FLAGS}"
    echo "Building in RELEASE mode ..."
fi

mkdir -p "${BUILD_DIR}"

# ── Compile ──────────────────────────────────────────────────
CMD="${CXX} ${STD} ${WARNINGS} ${FLAGS} ${INCLUDES} ${SOURCES[*]} -o ${BIN}"
echo "Running: ${CMD}"
eval "${CMD}"

echo ""
echo "✓ Build successful → ${BIN}"
echo ""
echo "Quick start:"
echo "  1. Generate a workload:"
echo "     python scripts/generate_workload.py --pattern zipf"
echo ""
echo "  2. Run the benchmark:"
echo "     ${BIN} data/workloads/workload.csv data/results/benchmark_results.csv"
echo ""
echo "  3. Launch the dashboard:"
echo "     cd dashboard && streamlit run app.py"
