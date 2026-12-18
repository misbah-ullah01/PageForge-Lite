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
├── tests/                  # GoogleTest unit & integration tests per member
├── scripts/                # Experiment runner (Misbah) & graphing script (Ahmad)
├── report/                 # Final 4–5 page report
└── student_traces/         # Provided traces, index ops, and expected tiny outputs
```

> **Note for Teammates & AI Coding Agents:** Please read [TEAM_AGENT_GUIDE.md](TEAM_AGENT_GUIDE.md) before writing or modifying any files.

---

## Building the Project

### Standard Build
```bash
cmake -S . -B build
cmake --build build
```

### Build with AddressSanitizer (Linux / macOS / WSL)
```bash
cmake -S . -B build -DENABLE_ASAN=ON
cmake --build build
```

### Windows (MinGW)
```powershell
cmake -S . -B build -G "MinGW Makefiles"
cmake --build build
```

### Running Tests
```bash
ctest --test-dir build --output-on-failure
```

---

## CLI Usage

### Buffer Pool Simulator (`./sim`)
```bash
./build/sim <trace_file> <frames> <policy>
# policy = lru | clock | lru2 | arc
```
Output format (single CSV line, 4 decimal places for `hit_ratio`):
```text
<policy>,<frames>,<hits>,<misses>,<evictions>,<writebacks>,<hit_ratio>
```

### Index Simulator (`./index_sim`)
```bash
./build/index_sim <ops_file> <hash|btree> <frames> <policy> [--dump]
```

---

## Expected Verification Targets (`tiny.trace`, 3 frames)

| Policy | Hits | Misses | Evictions | Write-backs | Hit Ratio | Owner |
| :--- | :---: | :---: | :---: | :---: | :---: | :--- |
| `lru` | 4 | 20 | 17 | 4 | `0.1667` | Misbah |
| `clock` | 3 | 21 | 18 | 4 | `0.1250` | Raja Hamza |
| `lru2` | 9 | 15 | 12 | 3 | `0.3750` | Misbah |
| `arc` | 6 | 18 | 15 | 4 | `0.2500` | Ahmad |
