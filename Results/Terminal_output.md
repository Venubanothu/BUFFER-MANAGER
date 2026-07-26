(venv) thilok@DESKTOP-3AAOK0O:/mnt/d/sem6/DBMS/LAB/TermProject$ make clean

make clean-data

make clean-sqlite

streamlit run app.py                                                              
rm -rf build
✓ Cleaned build artefacts.
rm -f data/results/*.csv data/workloads/*.csv
✓ Cleaned data files.
rm -f sqlite_baseline/sqlite3.h sqlite_baseline/sqlite3.c
✓ Removed SQLite amalgamation.
mkdir -p build
g++ -std=c++17 -Wall -Wextra -Wpedantic -Iinclude -O2 -DNDEBUG -c src/BufferManager.cpp -o build/BufferManager.o
g++ -std=c++17 -Wall -Wextra -Wpedantic -Iinclude -O2 -DNDEBUG -c src/ReplacementPolicies.cpp -o build/ReplacementPolicies.o
g++ -std=c++17 -Wall -Wextra -Wpedantic -Iinclude -O2 -DNDEBUG -c src/TableStore.cpp -o build/TableStore.o
g++ -std=c++17 -Wall -Wextra -Wpedantic -Iinclude -O2 -DNDEBUG -c src/QueryExecutor.cpp -o build/QueryExecutor.o
g++ -std=c++17 -Wall -Wextra -Wpedantic -Iinclude -O2 -DNDEBUG -c src/main.cpp -o build/main.o
g++ -std=c++17 -Wall -Wextra -Wpedantic -Iinclude -O2 -DNDEBUG build/BufferManager.o build/ReplacementPolicies.o build/TableStore.o build/QueryExecutor.o build/main.o -o build/buffer_manager
✓ Release build: build/buffer_manager
Generating workload:
  Pattern     : zipf
  Num pages   : 50
  Num ops     : 1000
  Write ratio : 20%
  Seed        : 42
  Zipf skew   : 1.2

  Total ops   : 1000  (reads=814, writes=186)
  Unique pages: 50 / 50

✓ Workload written to: data/workloads/workload.csv

==============================================================================    
  Dataset Size: 100 students (10 courses, 200 enrollments)
==============================================================================    

┌────────────────────────────────────────────────────────┐
│                    Database Schema                     │
├──────────────┬───────────┬─────────────┬──────────────┤
│ Table        │ Rows      │ Pages       │ Page IDs     │
├──────────────┼───────────┼─────────────┼──────────────┤
│ Students     │ 100       │ 1           │ 0–0        │
│ Courses      │ 10        │ 1           │ 1–1        │
│ Enrollments  │ 200       │ 1           │ 2–2        │
└──────────────┴───────────┴─────────────┴──────────────┘
  Total pages on disk: 3

Running benchmarks...
------------------------------------------------------------------------------    

Buffer Size = 4 frames
  [LRU    buf=4 ]  SELECTION  rows=0     hits=0     misses=1    io=1    hit%=0.0  time=0.017ms
  [LRU    buf=4 ]  JOIN       rows=200   hits=199   misses=3    io=3    hit%=98.5  time=0.022ms
  [MRU    buf=4 ]  SELECTION  rows=0     hits=0     misses=1    io=1    hit%=0.0  time=0.003ms
  [MRU    buf=4 ]  JOIN       rows=200   hits=199   misses=3    io=3    hit%=98.5  time=0.021ms
  [CLOCK  buf=4 ]  SELECTION  rows=0     hits=0     misses=1    io=1    hit%=0.0  time=0.002ms
  [CLOCK  buf=4 ]  JOIN       rows=200   hits=199   misses=3    io=3    hit%=98.5  time=0.019ms

Buffer Size = 8 frames
  [LRU    buf=8 ]  SELECTION  rows=0     hits=0     misses=1    io=1    hit%=0.0  time=0.003ms
  [LRU    buf=8 ]  JOIN       rows=200   hits=199   misses=3    io=3    hit%=98.5  time=0.025ms
  [MRU    buf=8 ]  SELECTION  rows=0     hits=0     misses=1    io=1    hit%=0.0  time=0.002ms
  [MRU    buf=8 ]  JOIN       rows=200   hits=199   misses=3    io=3    hit%=98.5  time=0.025ms
  [CLOCK  buf=8 ]  SELECTION  rows=0     hits=0     misses=1    io=1    hit%=0.0  time=0.002ms
  [CLOCK  buf=8 ]  JOIN       rows=200   hits=199   misses=3    io=3    hit%=98.5  time=0.027ms

Buffer Size = 16 frames
  [LRU    buf=16]  SELECTION  rows=0     hits=0     misses=1    io=1    hit%=0.0  time=0.003ms
  [LRU    buf=16]  JOIN       rows=200   hits=199   misses=3    io=3    hit%=98.5  time=0.020ms
  [MRU    buf=16]  SELECTION  rows=0     hits=0     misses=1    io=1    hit%=0.0  time=0.003ms
  [MRU    buf=16]  JOIN       rows=200   hits=199   misses=3    io=3    hit%=98.5  time=0.029ms
  [CLOCK  buf=16]  SELECTION  rows=0     hits=0     misses=1    io=1    hit%=0.0  time=0.002ms
  [CLOCK  buf=16]  JOIN       rows=200   hits=199   misses=3    io=3    hit%=98.5  time=0.019ms

Buffer Size = 32 frames
  [LRU    buf=32]  SELECTION  rows=0     hits=0     misses=1    io=1    hit%=0.0  time=0.003ms
  [LRU    buf=32]  JOIN       rows=200   hits=199   misses=3    io=3    hit%=98.5  time=0.027ms
  [MRU    buf=32]  SELECTION  rows=0     hits=0     misses=1    io=1    hit%=0.0  time=0.003ms
  [MRU    buf=32]  JOIN       rows=200   hits=199   misses=3    io=3    hit%=98.5  time=0.021ms
  [CLOCK  buf=32]  SELECTION  rows=0     hits=0     misses=1    io=1    hit%=0.0  time=0.003ms
  [CLOCK  buf=32]  JOIN       rows=200   hits=199   misses=3    io=3    hit%=98.5  time=0.029ms

Buffer Size = 64 frames
  [LRU    buf=64]  SELECTION  rows=0     hits=0     misses=1    io=1    hit%=0.0  time=0.003ms
  [LRU    buf=64]  JOIN       rows=200   hits=199   misses=3    io=3    hit%=98.5  time=0.025ms
  [MRU    buf=64]  SELECTION  rows=0     hits=0     misses=1    io=1    hit%=0.0  time=0.003ms
  [MRU    buf=64]  JOIN       rows=200   hits=199   misses=3    io=3    hit%=98.5  time=0.020ms
  [CLOCK  buf=64]  SELECTION  rows=0     hits=0     misses=1    io=1    hit%=0.0  time=0.003ms
  [CLOCK  buf=64]  JOIN       rows=200   hits=199   misses=3    io=3    hit%=98.5  time=0.016ms

==============================================================================    
  Dataset Size: 500 students (20 courses, 1000 enrollments)
==============================================================================    

┌────────────────────────────────────────────────────────┐
│                    Database Schema                     │
├──────────────┬───────────┬─────────────┬──────────────┤
│ Table        │ Rows      │ Pages       │ Page IDs     │
├──────────────┼───────────┼─────────────┼──────────────┤
│ Students     │ 500       │ 4           │ 0–3        │
│ Courses      │ 20        │ 1           │ 4–4        │
│ Enrollments  │ 1000      │ 4           │ 5–8        │
└──────────────┴───────────┴─────────────┴──────────────┘
  Total pages on disk: 9

Running benchmarks...
------------------------------------------------------------------------------    

Buffer Size = 4 frames
  [LRU    buf=4 ]  SELECTION  rows=200   hits=0     misses=4    io=4    hit%=0.0  time=0.005ms
  [LRU    buf=4 ]  JOIN       rows=1000  hits=999   misses=21   io=21   hit%=97.9  time=0.142ms
  [MRU    buf=4 ]  SELECTION  rows=200   hits=0     misses=4    io=4    hit%=0.0  time=0.006ms
  [MRU    buf=4 ]  JOIN       rows=1000  hits=991   misses=29   io=29   hit%=97.2  time=0.113ms
  [CLOCK  buf=4 ]  SELECTION  rows=200   hits=0     misses=4    io=4    hit%=0.0  time=0.006ms
  [CLOCK  buf=4 ]  JOIN       rows=1000  hits=996   misses=24   io=24   hit%=97.6  time=0.117ms

Buffer Size = 8 frames
  [LRU    buf=8 ]  SELECTION  rows=200   hits=0     misses=4    io=4    hit%=0.0  time=0.006ms
  [LRU    buf=8 ]  JOIN       rows=1000  hits=1011  misses=9    io=9    hit%=99.1  time=0.133ms
  [MRU    buf=8 ]  SELECTION  rows=200   hits=0     misses=4    io=4    hit%=0.0  time=0.006ms
  [MRU    buf=8 ]  JOIN       rows=1000  hits=1010  misses=10   io=10   hit%=99.0  time=0.107ms
  [CLOCK  buf=8 ]  SELECTION  rows=200   hits=0     misses=4    io=4    hit%=0.0  time=0.004ms
  [CLOCK  buf=8 ]  JOIN       rows=1000  hits=1011  misses=9    io=9    hit%=99.1  time=0.111ms

Buffer Size = 16 frames
  [LRU    buf=16]  SELECTION  rows=200   hits=0     misses=4    io=4    hit%=0.0  time=0.005ms
  [LRU    buf=16]  JOIN       rows=1000  hits=1011  misses=9    io=9    hit%=99.1  time=0.110ms
  [MRU    buf=16]  SELECTION  rows=200   hits=0     misses=4    io=4    hit%=0.0  time=0.006ms
  [MRU    buf=16]  JOIN       rows=1000  hits=1011  misses=9    io=9    hit%=99.1  time=0.155ms
  [CLOCK  buf=16]  SELECTION  rows=200   hits=0     misses=4    io=4    hit%=0.0  time=0.005ms
  [CLOCK  buf=16]  JOIN       rows=1000  hits=1011  misses=9    io=9    hit%=99.1  time=0.113ms

Buffer Size = 32 frames
  [LRU    buf=32]  SELECTION  rows=200   hits=0     misses=4    io=4    hit%=0.0  time=0.006ms
  [LRU    buf=32]  JOIN       rows=1000  hits=1011  misses=9    io=9    hit%=99.1  time=0.112ms
  [MRU    buf=32]  SELECTION  rows=200   hits=0     misses=4    io=4    hit%=0.0  time=0.005ms
  [MRU    buf=32]  JOIN       rows=1000  hits=1011  misses=9    io=9    hit%=99.1  time=0.112ms
  [CLOCK  buf=32]  SELECTION  rows=200   hits=0     misses=4    io=4    hit%=0.0  time=0.005ms
  [CLOCK  buf=32]  JOIN       rows=1000  hits=1011  misses=9    io=9    hit%=99.1  time=0.114ms

Buffer Size = 64 frames
  [LRU    buf=64]  SELECTION  rows=200   hits=0     misses=4    io=4    hit%=0.0  time=0.006ms
  [LRU    buf=64]  JOIN       rows=1000  hits=1011  misses=9    io=9    hit%=99.1  time=0.171ms
  [MRU    buf=64]  SELECTION  rows=200   hits=0     misses=4    io=4    hit%=0.0  time=0.006ms
  [MRU    buf=64]  JOIN       rows=1000  hits=1011  misses=9    io=9    hit%=99.1  time=0.166ms
  [CLOCK  buf=64]  SELECTION  rows=200   hits=0     misses=4    io=4    hit%=0.0  time=0.005ms
  [CLOCK  buf=64]  JOIN       rows=1000  hits=1011  misses=9    io=9    hit%=99.1  time=0.129ms

==============================================================================    
  Dataset Size: 1000 students (40 courses, 2000 enrollments)
==============================================================================    

┌────────────────────────────────────────────────────────┐
│                    Database Schema                     │
├──────────────┬───────────┬─────────────┬──────────────┤
│ Table        │ Rows      │ Pages       │ Page IDs     │
├──────────────┼───────────┼─────────────┼──────────────┤
│ Students     │ 1000      │ 7           │ 0–6        │
│ Courses      │ 40        │ 1           │ 7–7        │
│ Enrollments  │ 2000      │ 8           │ 8–15        │
└──────────────┴───────────┴─────────────┴──────────────┘
  Total pages on disk: 16

Running benchmarks...
------------------------------------------------------------------------------    

Buffer Size = 4 frames
  [LRU    buf=4 ]  SELECTION  rows=500   hits=0     misses=7    io=7    hit%=0.0  time=0.007ms
  [LRU    buf=4 ]  JOIN       rows=2000  hits=1986  misses=77   io=77   hit%=96.3  time=0.340ms
  [MRU    buf=4 ]  SELECTION  rows=500   hits=0     misses=7    io=7    hit%=0.0  time=0.008ms
  [MRU    buf=4 ]  JOIN       rows=2000  hits=1981  misses=82   io=82   hit%=96.0  time=0.341ms
  [CLOCK  buf=4 ]  SELECTION  rows=500   hits=0     misses=7    io=7    hit%=0.0  time=0.007ms
  [CLOCK  buf=4 ]  JOIN       rows=2000  hits=1986  misses=77   io=77   hit%=96.3  time=0.422ms

Buffer Size = 8 frames
  [LRU    buf=8 ]  SELECTION  rows=500   hits=0     misses=7    io=7    hit%=0.0  time=0.013ms
  [LRU    buf=8 ]  JOIN       rows=2000  hits=1999  misses=64   io=64   hit%=96.9  time=0.353ms
  [MRU    buf=8 ]  SELECTION  rows=500   hits=0     misses=7    io=7    hit%=0.0  time=0.009ms
  [MRU    buf=8 ]  JOIN       rows=2000  hits=2002  misses=61   io=61   hit%=97.0  time=0.474ms
  [CLOCK  buf=8 ]  SELECTION  rows=500   hits=0     misses=7    io=7    hit%=0.0  time=0.009ms
  [CLOCK  buf=8 ]  JOIN       rows=2000  hits=1993  misses=70   io=70   hit%=96.6  time=0.436ms

Buffer Size = 16 frames
  [LRU    buf=16]  SELECTION  rows=500   hits=0     misses=7    io=7    hit%=0.0  time=0.015ms
  [LRU    buf=16]  JOIN       rows=2000  hits=2047  misses=16   io=16   hit%=99.2  time=0.424ms
  [MRU    buf=16]  SELECTION  rows=500   hits=0     misses=7    io=7    hit%=0.0  time=0.009ms
  [MRU    buf=16]  JOIN       rows=2000  hits=2047  misses=16   io=16   hit%=99.2  time=0.375ms
  [CLOCK  buf=16]  SELECTION  rows=500   hits=0     misses=7    io=7    hit%=0.0  time=0.006ms
  [CLOCK  buf=16]  JOIN       rows=2000  hits=2047  misses=16   io=16   hit%=99.2  time=0.341ms

Buffer Size = 32 frames
  [LRU    buf=32]  SELECTION  rows=500   hits=0     misses=7    io=7    hit%=0.0  time=0.008ms
  [LRU    buf=32]  JOIN       rows=2000  hits=2047  misses=16   io=16   hit%=99.2  time=0.524ms
  [MRU    buf=32]  SELECTION  rows=500   hits=0     misses=7    io=7    hit%=0.0  time=0.008ms
  [MRU    buf=32]  JOIN       rows=2000  hits=2047  misses=16   io=16   hit%=99.2  time=0.587ms
  [CLOCK  buf=32]  SELECTION  rows=500   hits=0     misses=7    io=7    hit%=0.0  time=0.006ms
  [CLOCK  buf=32]  JOIN       rows=2000  hits=2047  misses=16   io=16   hit%=99.2  time=0.366ms

Buffer Size = 64 frames
  [LRU    buf=64]  SELECTION  rows=500   hits=0     misses=7    io=7    hit%=0.0  time=0.010ms
  [LRU    buf=64]  JOIN       rows=2000  hits=2047  misses=16   io=16   hit%=99.2  time=0.425ms
  [MRU    buf=64]  SELECTION  rows=500   hits=0     misses=7    io=7    hit%=0.0  time=0.008ms
  [MRU    buf=64]  JOIN       rows=2000  hits=2047  misses=16   io=16   hit%=99.2  time=0.459ms
  [CLOCK  buf=64]  SELECTION  rows=500   hits=0     misses=7    io=7    hit%=0.0  time=0.007ms
  [CLOCK  buf=64]  JOIN       rows=2000  hits=2047  misses=16   io=16   hit%=99.2  time=0.310ms

==============================================================================    
  Dataset Size: 2000 students (80 courses, 4000 enrollments)
==============================================================================    

┌────────────────────────────────────────────────────────┐
│                    Database Schema                     │
├──────────────┬───────────┬─────────────┬──────────────┤
│ Table        │ Rows      │ Pages       │ Page IDs     │
├──────────────┼───────────┼─────────────┼──────────────┤
│ Students     │ 2000      │ 14          │ 0–13        │
│ Courses      │ 80        │ 1           │ 14–14        │
│ Enrollments  │ 4000      │ 16          │ 15–30        │
└──────────────┴───────────┴─────────────┴──────────────┘
  Total pages on disk: 31

Running benchmarks...
------------------------------------------------------------------------------    

Buffer Size = 4 frames
  [LRU    buf=4 ]  SELECTION  rows=1000  hits=0     misses=14   io=14   hit%=0.0  time=0.010ms
  [LRU    buf=4 ]  JOIN       rows=4000  hits=3972  misses=266  io=266  hit%=93.7  time=1.342ms
  [MRU    buf=4 ]  SELECTION  rows=1000  hits=0     misses=14   io=14   hit%=0.0  time=0.029ms
  [MRU    buf=4 ]  JOIN       rows=4000  hits=3959  misses=279  io=279  hit%=93.4  time=1.196ms
  [CLOCK  buf=4 ]  SELECTION  rows=1000  hits=0     misses=14   io=14   hit%=0.0  time=0.013ms
  [CLOCK  buf=4 ]  JOIN       rows=4000  hits=3972  misses=266  io=266  hit%=93.7  time=1.158ms

Buffer Size = 8 frames
  [LRU    buf=8 ]  SELECTION  rows=1000  hits=0     misses=14   io=14   hit%=0.0  time=0.015ms
  [LRU    buf=8 ]  JOIN       rows=4000  hits=3972  misses=266  io=266  hit%=93.7  time=1.284ms
  [MRU    buf=8 ]  SELECTION  rows=1000  hits=0     misses=14   io=14   hit%=0.0  time=0.015ms
  [MRU    buf=8 ]  JOIN       rows=4000  hits=3978  misses=260  io=260  hit%=93.9  time=1.287ms
  [CLOCK  buf=8 ]  SELECTION  rows=1000  hits=0     misses=14   io=14   hit%=0.0  time=0.013ms
  [CLOCK  buf=8 ]  JOIN       rows=4000  hits=3972  misses=266  io=266  hit%=93.7  time=1.078ms

Buffer Size = 16 frames
  [LRU    buf=16]  SELECTION  rows=1000  hits=0     misses=14   io=14   hit%=0.0  time=0.019ms
  [LRU    buf=16]  JOIN       rows=4000  hits=3999  misses=239  io=239  hit%=94.4  time=1.037ms
  [MRU    buf=16]  SELECTION  rows=1000  hits=0     misses=14   io=14   hit%=0.0  time=0.014ms
  [MRU    buf=16]  JOIN       rows=4000  hits=4073  misses=165  io=165  hit%=96.1  time=1.230ms
  [CLOCK  buf=16]  SELECTION  rows=1000  hits=0     misses=14   io=14   hit%=0.0  time=0.013ms
  [CLOCK  buf=16]  JOIN       rows=4000  hits=3991  misses=247  io=247  hit%=94.2  time=0.963ms

Buffer Size = 32 frames
  [LRU    buf=32]  SELECTION  rows=1000  hits=0     misses=14   io=14   hit%=0.0  time=0.013ms
  [LRU    buf=32]  JOIN       rows=4000  hits=4207  misses=31   io=31   hit%=99.3  time=1.525ms
  [MRU    buf=32]  SELECTION  rows=1000  hits=0     misses=14   io=14   hit%=0.0  time=0.013ms
  [MRU    buf=32]  JOIN       rows=4000  hits=4207  misses=31   io=31   hit%=99.3  time=1.121ms
  [CLOCK  buf=32]  SELECTION  rows=1000  hits=0     misses=14   io=14   hit%=0.0  time=0.012ms
  [CLOCK  buf=32]  JOIN       rows=4000  hits=4207  misses=31   io=31   hit%=99.3  time=0.979ms

Buffer Size = 64 frames
  [LRU    buf=64]  SELECTION  rows=1000  hits=0     misses=14   io=14   hit%=0.0  time=0.017ms
  [LRU    buf=64]  JOIN       rows=4000  hits=4207  misses=31   io=31   hit%=99.3  time=1.215ms
  [MRU    buf=64]  SELECTION  rows=1000  hits=0     misses=14   io=14   hit%=0.0  time=0.015ms
  [MRU    buf=64]  JOIN       rows=4000  hits=4207  misses=31   io=31   hit%=99.3  time=1.171ms
  [CLOCK  buf=64]  SELECTION  rows=1000  hits=0     misses=14   io=14   hit%=0.0  time=0.016ms
  [CLOCK  buf=64]  JOIN       rows=4000  hits=4207  misses=31   io=31   hit%=99.3  time=1.011ms

==============================================================================    
  Dataset Size: 5000 students (200 courses, 10000 enrollments)
==============================================================================    

┌────────────────────────────────────────────────────────┐
│                    Database Schema                     │
├──────────────┬───────────┬─────────────┬──────────────┤
│ Table        │ Rows      │ Pages       │ Page IDs     │
├──────────────┼───────────┼─────────────┼──────────────┤
│ Students     │ 5000      │ 35          │ 0–34        │
│ Courses      │ 200       │ 2           │ 35–36        │
│ Enrollments  │ 10000     │ 40          │ 37–76        │
└──────────────┴───────────┴─────────────┴──────────────┘
  Total pages on disk: 77

Running benchmarks...
------------------------------------------------------------------------------    

Buffer Size = 4 frames
  [LRU    buf=4 ]  SELECTION  rows=2500  hits=0     misses=35   io=35   hit%=0.0  time=0.024ms
  [LRU    buf=4 ]  JOIN       rows=10000  hits=9864  misses=1571  io=1571  hit%=86.3  time=4.291ms
  [MRU    buf=4 ]  SELECTION  rows=2500  hits=0     misses=35   io=35   hit%=0.0  time=0.031ms
  [MRU    buf=4 ]  JOIN       rows=10000  hits=9797  misses=1638  io=1638  hit%=85.7  time=3.956ms
  [CLOCK  buf=4 ]  SELECTION  rows=2500  hits=0     misses=35   io=35   hit%=0.0  time=0.026ms
  [CLOCK  buf=4 ]  JOIN       rows=10000  hits=9859  misses=1576  io=1576  hit%=86.2  time=4.091ms

Buffer Size = 8 frames
  [LRU    buf=8 ]  SELECTION  rows=2500  hits=0     misses=35   io=35   hit%=0.0  time=0.030ms
  [LRU    buf=8 ]  JOIN       rows=10000  hits=9864  misses=1571  io=1571  hit%=86.3  time=4.045ms
  [MRU    buf=8 ]  SELECTION  rows=2500  hits=0     misses=35   io=35   hit%=0.0  time=0.031ms
  [MRU    buf=8 ]  JOIN       rows=10000  hits=9817  misses=1618  io=1618  hit%=85.9  time=3.688ms
  [CLOCK  buf=8 ]  SELECTION  rows=2500  hits=0     misses=35   io=35   hit%=0.0  time=0.027ms
  [CLOCK  buf=8 ]  JOIN       rows=10000  hits=9864  misses=1571  io=1571  hit%=86.3  time=3.840ms

Buffer Size = 16 frames
  [LRU    buf=16]  SELECTION  rows=2500  hits=0     misses=35   io=35   hit%=0.0  time=0.027ms
  [LRU    buf=16]  JOIN       rows=10000  hits=9864  misses=1571  io=1571  hit%=86.3  time=4.377ms
  [MRU    buf=16]  SELECTION  rows=2500  hits=0     misses=35   io=35   hit%=0.0  time=0.034ms
  [MRU    buf=16]  JOIN       rows=10000  hits=9904  misses=1531  io=1531  hit%=86.6  time=3.917ms
  [CLOCK  buf=16]  SELECTION  rows=2500  hits=0     misses=35   io=35   hit%=0.0  time=0.025ms
  [CLOCK  buf=16]  JOIN       rows=10000  hits=9864  misses=1571  io=1571  hit%=86.3  time=3.587ms

Buffer Size = 32 frames
  [LRU    buf=32]  SELECTION  rows=2500  hits=0     misses=35   io=35   hit%=0.0  time=0.037ms
  [LRU    buf=32]  JOIN       rows=10000  hits=9998  misses=1437  io=1437  hit%=87.4  time=3.982ms
  [MRU    buf=32]  SELECTION  rows=2500  hits=0     misses=35   io=35   hit%=0.0  time=0.031ms
  [MRU    buf=32]  JOIN       rows=10000  hits=10298  misses=1137  io=1137  hit%=90.1  time=3.907ms
  [CLOCK  buf=32]  SELECTION  rows=2500  hits=0     misses=35   io=35   hit%=0.0  time=0.031ms
  [CLOCK  buf=32]  JOIN       rows=10000  hits=9950  misses=1485  io=1485  hit%=87.0  time=3.656ms

Buffer Size = 64 frames
  [LRU    buf=64]  SELECTION  rows=2500  hits=0     misses=35   io=35   hit%=0.0  time=0.035ms
  [LRU    buf=64]  JOIN       rows=10000  hits=11358  misses=77   io=77   hit%=99.3  time=3.942ms
  [MRU    buf=64]  SELECTION  rows=2500  hits=0     misses=35   io=35   hit%=0.0  time=0.034ms
  [MRU    buf=64]  JOIN       rows=10000  hits=11248  misses=187  io=187  hit%=98.4  time=4.838ms
  [CLOCK  buf=64]  SELECTION  rows=2500  hits=0     misses=35   io=35   hit%=0.0  time=0.046ms
  [CLOCK  buf=64]  JOIN       rows=10000  hits=11358  misses=77   io=77   hit%=99.3  time=4.277ms
------------------------------------------------------------------------------    

✓ Results written to: data/workloads/workload.csv

Key insight:
  Larger datasets create more pages, increasing buffer pressure.
  Policy differences become more pronounced as dataset grows.
-bash: ./data/results/benchmark_results.csv: No such file or directory
python3 scripts/download_sqlite.py
Fetching https://www.sqlite.org/2024/sqlite-amalgamation-3460100.zip ...
Extracting sqlite3.h and sqlite3.c ...
  ✓  /mnt/d/sem6/DBMS/LAB/TermProject/sqlite_baseline/sqlite3.c
  ✓  /mnt/d/sem6/DBMS/LAB/TermProject/sqlite_baseline/sqlite3.h
Done — SQLite amalgamation ready.
gcc -O2 -Isqlite_baseline sqlite_baseline/sqlite3.c sqlite_baseline/sqlite_runner.c -o build/sqlite_runner -lpthread -ldl -lm
✓ Compiled with bundled SQLite (no system lib needed)
✓ SQLite runner: build/sqlite_runner

========================================
  Dataset: 100 students
========================================
  Creating schema and inserting data...
  Running SELECTION...
    rows=27  hits=1  misses=1  hit%=50.0  io=1  time=0.942ms
  Running JOIN...
    rows=128  hits=2  misses=2  hit%=50.0  io=2  time=1.059ms

========================================
  Dataset: 500 students
========================================
  Creating schema and inserting data...
  Running SELECTION...
    rows=135  hits=1  misses=5  hit%=16.7  io=5  time=1.525ms
  Running JOIN...
    rows=695  hits=996  misses=6  hit%=99.4  io=6  time=1.713ms

========================================
  Dataset: 1000 students
========================================
  Creating schema and inserting data...
  Running SELECTION...
    rows=247  hits=1  misses=8  hit%=11.1  io=8  time=1.889ms
  Running JOIN...
    rows=1334  hits=1994  misses=9  hit%=99.6  io=9  time=2.367ms

========================================
  Dataset: 2000 students
========================================
  Creating schema and inserting data...
  Running SELECTION...
    rows=507  hits=1  misses=15  hit%=6.2  io=15  time=3.064ms
  Running JOIN...
    rows=2678  hits=2819  misses=1192  hit%=70.3  io=1192  time=150.361ms

========================================
  Dataset: 5000 students
========================================
  Creating schema and inserting data...
  Running SELECTION...
    rows=1239  hits=1  misses=37  hit%=2.6  io=37  time=5.303ms
  Running JOIN...
    rows=6707  hits=2792  misses=7243  hit%=27.8  io=7243  time=806.337ms

✓ Results written to: data/results/sqlite_baseline.csv

  You can now view your Streamlit app in your browser.

  Local URL: http://localhost:8501
  Network URL: http://172.22.204.83:8501
