# 🗄️ QueryCraft – Buffer Manager Simulator

> **DBMS Project | Group: QUERY CRAFT**  
> Srujan Shyam Perumalla · Thummala Thilok · Nikitha Lenka · Rajaboina Naveen · Banothu Venu

---

## 📌 Overview

QueryCraft simulates a database **buffer pool manager** to evaluate and compare the efficiency of popular **page replacement strategies**:

| Strategy | Description |
|----------|-------------|
| **LRU**  | Evicts the page that has not been accessed for the longest time |
| **MRU**  | Evicts the most recently accessed page |
| **CLOCK**| A circular approximation of LRU using reference bits |

The core engine is built in **C++17** for precise memory control. Benchmarks are driven by synthetic workloads (configurable access patterns: Zipf, Sequential, Join) and visualised in an interactive **Streamlit** dashboard.

---

## 🗂️ Project Structure

```
QueryCraft_BufferManager/
├── data/
│   ├── workloads/          # Generated CSV workloads (op, page_id)
│   └── results/            # Benchmark output CSVs
├── include/
│   ├── BufferManager.h     # Core buffer pool interface
│   ├── Page.h              # Page & Frame structs
│   └── ReplacementPolicies.h  # LRU / MRU / CLOCK interfaces
├── src/
│   ├── BufferManager.cpp   # Buffer pool implementation
│   ├── ReplacementPolicies.cpp
│   └── main.cpp            # Benchmark harness
├── sqlite_baseline/
│   └── sqlite_runner.c     # SQLite C baseline queries
├── dashboard/
│   ├── app.py              # Streamlit dashboard
│   └── requirements.txt
├── scripts/
│   ├── build.sh            # Shell build helper
│   └── generate_workload.py
├── Makefile
└── README.md
```

---

## 🚀 Quick Start

### Prerequisites

| Tool | Version |
|------|---------|
| g++ | ≥ 9 (C++17) |
| Python | ≥ 3.10 |
| SQLite3 (dev) | any recent |

On Ubuntu/Debian:
```bash
sudo apt install build-essential libsqlite3-dev python3-pip
```

---

### 1 · Build the C++ engine

```bash
# Release build
make release

# Debug build (AddressSanitizer enabled)
make debug
```

The binary is placed at `build/buffer_manager`.

---

### 2 · Generate a workload

```bash
python3 scripts/generate_workload.py \
  --pattern    zipf   \   # zipf | uniform | selection | join
  --num-pages  50     \
  --num-ops    1000   \
  --write-ratio 0.2  \
  --skew       1.2
```

Output: `data/workloads/workload.csv`

---

### 3 · Run the benchmark

```bash
./build/buffer_manager \
    data/workloads/workload.csv \
    data/results/benchmark_results.csv
```

This runs **all three policies × all buffer sizes** (4, 8, 16, 32, 64 frames) and writes a CSV.

---

### 4 · Run the SQLite baseline

```bash
make sqlite
./build/sqlite_runner 500 data/results/sqlite_baseline.csv
```

---

### 5 · Launch the dashboard

```bash
make dashboard
# or manually:
cd dashboard
pip install -r requirements.txt
streamlit run app.py
```

Open `http://localhost:8501` in your browser.

---

### One-command pipeline

```bash
make bench        # generates workload + runs C++ benchmark
make dashboard    # opens Streamlit UI
```

---

## 📐 Architecture

### Buffer Pool

The `BufferManager` class maintains a fixed-size array of `Frame` objects. Each frame holds one 4 KB `Page`. A hash map (`pageTable_`) maps `pageId → frameIndex` for O(1) lookup.

```
fetchPage(id)
  ├── HIT  → update timestamp / refBit, increment pinCount
  └── MISS → findFreeFrame() or evictFrame()
               └── policy→selectVictim()
```

### Replacement Policies

All policies share the `IReplacementPolicy` interface:

```cpp
class IReplacementPolicy {
    virtual void onAccess(int frameIndex) = 0;
    virtual int  selectVictim(const vector<Frame>&) = 0;
    virtual void reset() = 0;
};
```

- **LRU / MRU** use an ordered list; `selectVictim` scans front (LRU) or back (MRU).
- **CLOCK** uses a circular hand and reference bits; gives pages a second chance before eviction.

### Pinned Blocks

Any page can be pinned with `pinPage(id)` or implicitly via `fetchPage`. Pinned frames are skipped by all replacement policies.

---

## 📊 Metrics Collected

| Metric | Description |
|--------|-------------|
| `buffer_hits` | Requests served from RAM |
| `buffer_misses` | Requests requiring a disk read |
| `hit_ratio` | `hits / (hits + misses) × 100` |
| `disk_reads` | Pages loaded from simulated disk |
| `disk_writes` | Dirty pages flushed to simulated disk |
| `total_io` | `disk_reads + disk_writes` |
| `evictions` | Frames replaced during misses |

---

## 🧪 Workload Patterns

| Pattern | Description |
|---------|-------------|
| `zipf` | Skewed hot-set; few pages accessed very frequently |
| `uniform` | All pages accessed with equal probability |
| `selection` | Linear sequential scan (mimics `SELECT *`) |
| `join` | Nested-loop join (outer pages repeated per inner scan) |

---

## 📅 Weekly Plan

| Week | Dates | Deliverable |
|------|-------|-------------|
| 1 | Mar 11–17 | Environment setup, struct design |
| 2 | Mar 18–24 | LRU + MRU implementation |
| 3 | Mar 25–31 | CLOCK + Pinned Blocks |
| 4 | Apr 1–7  | Benchmarking + SQLite integration |
| 5 | Apr 8–15 | Dashboard + Report + Demo |

---

## 👥 Group Members

| Name | Roll Number |
|------|------------|
| Srujan Shyam Perumalla | 23CS10053 |
| Thummala Thilok | 23CS10073 |
| Nikitha Lenka | 23CS10038 |
| Rajaboina Naveen | 23CS10058 |
| Banothu Venu | 23CS30012 |

---

## 📜 License

This project is developed for academic purposes under the DBMS course.




make clean

make clean-data

make clean-sqlite

make release

python3 scripts/generate_workload.py --pattern zipf --num-pages 50 --num-ops 1000 --write-ratio 0.2 --skew 1.2

./build/buffer_manager data/workloads/workload.csv 
./data/results/benchmark_results.csv

make sqlite

./build/sqlite_runner data/results/sqlite_baseline.csv

cd dashboard


streamlit run app.py
