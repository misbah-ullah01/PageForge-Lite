# PageForge Lite

**Course:** CS342 — Advanced Database Management Systems (GIKI)  
**Language:** C++17 (STL + GoogleTest)  
**Team Members:** Misbah Ullah, Ahmad, Raja Hamza  

PageForge Lite is a C++17 database buffer pool and index simulator that evaluates four page-replacement policies (**LRU**, **Clock**, **LRU-2**, **ARC**) across raw page-access traces and two disk-paged indexes (**Extendible Hash** and **B+Tree**).

---

## Repository Structure

```text
PageForge-Lite/
├── CMakeLists.txt          # [Misbah]     C++17, GoogleTest, optional ASan
├── README.md               # [All]        Build & usage documentation
├── TEAM_AGENT_GUIDE.md     # [All]        Strict module ownership & AI agent collaboration guide
├── docs/                   # Reference project specification & work division guide
├── include/
│   ├── policy.h            # [Misbah]     Abstract Policy interface
│   ├── trace_reader.h      # [Misbah]     Trace file parser (<page_id> <R|W>)
│   ├── buffer_pool.h       # [Misbah]     BufferPool simulator
│   ├── lru_policy.h        # [Misbah]     LRU policy
│   ├── lru2_policy.h       # [Misbah]     LRU-2 policy
│   ├── arc_policy.h        # [Ahmad]      ARC policy
│   ├── extendible_hash.h   # [Ahmad]      Extendible Hash index
│   ├── clock_policy.h      # [Raja Hamza] Clock policy
│   ├── index_base.h        # [Raja Hamza] Common index interface / page-access logger
│   └── bplus_tree.h        # [Raja Hamza] B+Tree index
├── src/                    # Corresponding .cpp implementations & CLI entry points
├── tests/                  # GoogleTest & verification tests per member
├── scripts/                # run_experiments.py (Misbah) & plot_graphs.py (Ahmad)
├── report/                 # Final 4–5 page report & generated CSV/figures
└── student_traces/         # Provided traces, index ops, and expected tiny outputs
```

> **Note for Teammates & AI Coding Agents:** Please read [TEAM_AGENT_GUIDE.md](TEAM_AGENT_GUIDE.md) before writing or modifying any files.

---

## Building the Project

### Windows (MinGW)
```powershell
cmake -S . -B build -G "MinGW Makefiles"
cmake --build build
```

### Linux / macOS / WSL
```bash
cmake -S . -B build
cmake --build build
```

### Linux / macOS / WSL with AddressSanitizer
```bash
cmake -S . -B build -DENABLE_ASAN=ON
cmake --build build
```

---

## Running Tests

Run all GoogleTest suites:
```bash
ctest --test-dir build --output-on-failure
```

Or run the Misbah GoogleTest binary directly:
```bash
# Windows
.\build\pageforge_tests.exe

# Linux / macOS / WSL
./build/pageforge_tests
```

---

## CLI Usage

### Buffer Pool Simulator (`./sim`)
```bash
# Linux / macOS / WSL
./build/sim <trace_file> <frames> <policy>

# Windows
.\build\sim.exe <trace_file> <frames> <policy>
```
Where `<policy>` is `lru | clock | lru2 | arc`.  
Prints exactly one CSV line:
```text
<policy>,<frames>,<hits>,<misses>,<evictions>,<writebacks>,<hit_ratio>
```

Example (`tiny.trace`, 3 frames):
```bash
./build/sim student_traces/traces/tiny.trace 3 lru
# lru,3,4,20,17,4,0.1667

./build/sim student_traces/traces/tiny.trace 3 clock
# clock,3,3,21,18,4,0.1250

./build/sim student_traces/traces/tiny.trace 3 lru2
# lru2,3,9,15,12,3,0.3750

./build/sim student_traces/traces/tiny.trace 3 arc
# arc,3,6,18,15,4,0.2500
```

### Index Simulator (`./index_sim`)
```bash
# Linux / macOS / WSL
./build/index_sim <ops_file> <hash|btree> <frames> <policy> [--dump]

# Windows
.\build\index_sim.exe <ops_file> <hash|btree> <frames> <policy> [--dump]
```

Example:
```bash
./build/index_sim student_traces/traces/idx_tiny_hash.ops hash 32 lru --dump
# ... 30 page-access lines matching student_traces/expected/idx_tiny_hash_page_accesses.txt
# hash,3,4,2,2,1,30
# lru,32,25,5,0,0,0.8333

./build/index_sim student_traces/traces/idx_tiny_btree.ops btree 32 lru --dump
# ... 56 page-access lines matching student_traces/expected/idx_tiny_btree_page_accesses.txt
# btree,3,9,5,1,1,8,56
# lru,32,47,9,0,0,0.8393
```

### Automated 48-Run Benchmark Script & Graphs
```bash
# Run all available experiments and export report/results.csv
python scripts/run_experiments.py

# Generate comparison figures from report/results.csv
python scripts/plot_graphs.py --input report/results.csv --output-dir report/figures
```

---

## Expected Verification Targets (`tiny.trace`, 3 frames)

| Policy | Hits | Misses | Evictions | Write-backs | Hit Ratio | Owner |
| :--- | :---: | :---: | :---: | :---: | :---: | :--- |
| `lru` | 4 | 20 | 17 | 4 | `0.1667` | Misbah |
| `clock` | 3 | 21 | 18 | 4 | `0.1250` | Raja Hamza |
| `lru2` | 9 | 15 | 12 | 3 | `0.3750` | Misbah |
| `arc` | 6 | 18 | 15 | 4 | `0.2500` | Ahmad |
