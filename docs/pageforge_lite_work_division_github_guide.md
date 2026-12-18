# PageForge Lite — Team Work Division & Implementation Plan

**Course:** Advanced DBMS  
**Project:** PageForge Lite (Buffer Pool & Index Simulator in C++17)  
**Team Members:** Misbah, Ahmad, Raja Hamza  
**Timeline:** 3 Weeks (21 Days)

---

## 1. Workload & Marks Balance (~33.3% Each)

The 100 project marks (75 implementation + 25 report/viva) are divided evenly so every member implements at least one replacement policy, owns a core system component, writes unit tests, and contributes an equal share of the final report.

| Member | Core Modules Owned | Est. Code Weight | Report & Experiments | Total Share |
| :--- | :--- | :---: | :---: | :---: |
| **Misbah** | Simulator Core (`BufferPool`, `TraceReader`, `./sim`), `LRU`, `LRU-2`, Experiment Runner | ~25 / 75 | 1/3 Report + 48-Run Table | **~33.3%** |
| **Ahmad** | `ARC`, `Extendible Hash` Index, Graphing Script | ~25 / 75 | 1/3 Report + 3+ Graphs | **~33.3%** |
| **Raja Hamza** | `Clock`, Index CLI (`./index_sim`), `B+Tree` Index | ~25 / 75 | 1/3 Report + Index Analysis | **~33.3%** |

---

## 2. Repository Structure & File Ownership

To avoid merge conflicts and ensure **clear, traceable contributions on GitHub** (via `git log`, GitHub Insights, and Pull Requests), each team member owns specific source and test files.

```text
pageforge-lite/
├── CMakeLists.txt                  # [Misbah]     Build config (C++17, GoogleTest, ASan)
├── README.md                       # [All]        Setup, build, and run instructions
├── include/
│   ├── policy.h                    # [Misbah]     Abstract Policy interface
│   ├── buffer_pool.h               # [Misbah]     BufferPool simulator class
│   ├── trace_reader.h              # [Misbah]     Trace file parser
│   ├── lru_policy.h                # [Misbah]     LRU replacement policy
│   ├── lru2_policy.h               # [Misbah]     LRU-2 replacement policy
│   ├── arc_policy.h                # [Ahmad]      ARC replacement policy
│   ├── extendible_hash.h           # [Ahmad]      Extendible Hash index
│   ├── clock_policy.h              # [Raja Hamza] Clock replacement policy
│   ├── index_base.h                # [Raja Hamza] Common index interface / page-access logger
│   └── bplus_tree.h                # [Raja Hamza] B+Tree index
├── src/
│   ├── sim_main.cpp                # [Misbah]     Entry point for ./sim
│   ├── buffer_pool.cpp             # [Misbah]
│   ├── trace_reader.cpp            # [Misbah]
│   ├── lru_policy.cpp              # [Misbah]
│   ├── lru2_policy.cpp             # [Misbah]
│   ├── arc_policy.cpp              # [Ahmad]
│   ├── extendible_hash.cpp         # [Ahmad]
│   ├── clock_policy.cpp            # [Raja Hamza]
│   ├── bplus_tree.cpp              # [Raja Hamza]
│   └── index_sim_main.cpp          # [Raja Hamza] Entry point for ./index_sim
├── tests/
│   ├── test_sim_lru_lru2.cpp       # [Misbah]     Tests for BufferPool, LRU, LRU-2
│   ├── test_arc_hash.cpp           # [Ahmad]      Tests for ARC & Extendible Hash
│   └── test_clock_btree.cpp        # [Raja Hamza] Tests for Clock & B+Tree
├── scripts/
│   ├── run_experiments.py          # [Misbah]     Automates all 48 runs & exports CSV
│   └── plot_graphs.py              # [Ahmad]      Generates the required report graphs
└── report/
    └── report.md / report.pdf      # [All]        4–5 page final report
```

---

## 3. GitHub Workflow (Making Contributions Visible)

Since individual marks depend on **Git history and the viva**, follow these rules strictly:

1. **Branching Strategy:** Never push directly to `main`. Each member works on feature branches:
   - **Misbah:** `misbah/core-simulator`, `misbah/lru-lru2`, `misbah/experiment-runner`
   - **Ahmad:** `ahmad/arc-policy`, `ahmad/extendible-hash`, `ahmad/report-graphs`
   - **Raja Hamza:** `hamza/clock-policy`, `hamza/index-sim-cli`, `hamza/bplus-tree`
2. **Pull Requests (PRs) & Reviews:**
   - Open a PR into `main` after completing each module.
   - Require **at least 1 approval** from another team member before merging.
   - Use **"Create a merge commit"** or **"Squash and merge"** (never force-push over others' commits).
3. **Commit Message Convention:**
   - Use clear prefixes: `feat:`, `fix:`, `test:`, `docs:`, `refactor:`.
   - Example: `feat(arc): implement B1/B2 ghost list adaptation and eviction`
4. **GitHub Issues & Project Board:**
   - Create one GitHub Issue per module below, assign it to the owner, and link PRs using `Closes #<issue-number>`.

---

## 4. Detailed Member Responsibilities

### Member 1: Misbah — Simulator Core, LRU, LRU-2 & Experiment Runner
**Focus:** Foundation of the buffer pool simulator, recency/history policies, build system, and automated benchmarking.

#### Modules to Implement
1. **Build System & Core Interfaces (`CMakeLists.txt`, `policy.h`, `trace_reader.h/.cpp`)**
   - Configure CMake for C++17, GoogleTest, and AddressSanitizer (`-fsanitize=address -g`).
   - Define the `Policy` base class (`RecordAccess`, `Evict`, `Remove`, `Size`).
   - Implement `TraceReader` to parse `<page_id> <R|W>` lines and ignore `#` comments.
2. **Buffer Pool Simulator (`buffer_pool.h/.cpp`, `sim_main.cpp`)**
   - Track resident pages, dirty flags, hits, misses, evictions, and write-backs.
   - Follow exact rules: `W` marks dirty on hit or load; evicting a dirty page increments write-backs and clears the flag; end-of-trace pages are not flushed.
   - Implement `./sim <trace_file> <frames> <policy>` printing exactly:  
     `<policy>,<frames>,<hits>,<misses>,<evictions>,<writebacks>,<hit_ratio>` (4 decimal places).
3. **LRU Policy (`lru_policy.h/.cpp`)**
   - Use `std::list` + `std::unordered_map` for $O(1)$ access and eviction.
   - Verify against `tiny.trace` (3 frames): `Hits=4, Misses=20, Evictions=17, Write-backs=4, Hit ratio=0.1667`.
4. **LRU-2 Policy (`lru2_policy.h/.cpp`)**
   - Track the last 2 access timestamps (0-based trace line numbers) for each resident page.
   - Evict pages with `< 2` accesses first (earliest first access goes first); otherwise evict the page whose second most recent access is oldest. Delete history on eviction.
   - Verify against `tiny.trace` (3 frames): `Hits=9, Misses=15, Evictions=12, Write-backs=3, Hit ratio=0.3750`.
5. **Unit Tests & Experiment Script (`test_sim_lru_lru2.cpp`, `scripts/run_experiments.py`)**
   - Write GoogleTest suites for `BufferPool`, `LRU`, and `LRU-2`.
   - Write a script to run all **48 required experiments** (32 and 128 frames across all traces/indexes) and export results to CSV.

---

### Member 2: Ahmad — ARC Policy, Extendible Hash Index & Visualization
**Focus:** Adaptive replacement caching, dynamic hash indexing, and experimental data visualization.

#### Modules to Implement
1. **ARC Policy (`arc_policy.h/.cpp`)**
   - Implement Megiddo & Modha's ARC with capacity `c = frames`, `p = 0.0` (floating point), resident lists `T1, T2`, and ghost lists `B1, B2`.
   - Handle all 4 cases accurately:
     - Hit in `T1`: move to MRU of `T2`.
     - Hit in `B1`: `p = min(c, p + max(|B2|/|B1|, 1.0))`.
     - Hit in `B2`: `p = max(0.0, p - max(|B1|/|B2|, 1.0))`.
   - Ensure pages leaving `T1`/`T2` to ghost lists (or dropped when `|T1| == c` and `B1` is empty) count as evictions.
   - Verify against `tiny.trace` (3 frames): `Hits=6, Misses=18, Evictions=15, Write-backs=4, Hit ratio=0.2500`.
2. **Extendible Hash Index (`extendible_hash.h/.cpp`)**
   - Bucket capacity: 4 keys. Hash function: `hash(k) = k`, using the low `global_depth` bits.
   - Initial state (not counted as accesses): Directory = page `0`, `global_depth = 1`, buckets on pages `1` and `2` (`local_depth = 1`), next page ID = `3`.
   - Implement `Get`, `Insert` (with bucket split & directory doubling), and `Delete` (no merging/shrinking).
   - Emit exact page accesses to the buffer pool:
     - Split order: `W old_bucket`, `W new_bucket`, `W directory`, then retry from `R directory`.
   - Verify against `idx_tiny_hash.ops`:
     - Structure line: `hash,3,4,2,2,1,30`
     - `--dump` output must match `expected/` line-by-line.
3. **Unit Tests & Graphing (`test_arc_hash.cpp`, `scripts/plot_graphs.py`)**
   - Write GoogleTest suites for `ARC` and `ExtendibleHash`.
   - Generate at least 3 publication-quality graphs from the 48-run CSV for the report.

---

### Member 3: Raja Hamza — Clock Policy, Index Simulator CLI & B+Tree Index
**Focus:** Ring-buffer replacement, index CLI integration, and tree-based indexing with range scans.

#### Modules to Implement
1. **Clock Policy (`clock_policy.h/.cpp`)**
   - Fixed ring of `N` frames with reference bits; hand starts at frame `0`.
   - Fill free frames in order `0, 1, 2, ...`. On eviction, sweep hand: if bit is `1`, set to `0` and advance; if `0`, evict, place new page there, and advance hand by 1.
   - Verify against `tiny.trace` (3 frames): `Hits=3, Misses=21, Evictions=18, Write-backs=4, Hit ratio=0.1250`.
2. **Index Base & Index Simulator CLI (`index_base.h`, `index_sim_main.cpp`)**
   - Define the common interface/callback connecting index page touches (`R`/`W`) to `BufferPool` and optional `--dump` printing.
   - Parse operations files (`I <key>`, `G <key>`, `D <key>`, `S <lo> <hi>`).
   - Implement `./index_sim <ops_file> <hash|btree> <frames> <policy> [--dump]` printing `--dump` lines (if enabled), the index structure line, and the buffer pool summary line.
3. **B+Tree Index (`bplus_tree.h/.cpp`)**
   - Node capacity: at most 4 keys. Child selection: count keys `<= k`.
   - Initial state (not counted as accesses): Root is an empty leaf on page `1`, next page ID = `2`.
   - **Get:** `R` every node from root to leaf.
   - **Insert:** `R` internal nodes, `W` leaf. On leaf overflow (5 keys): left keeps 3, new right leaf gets 2 + old next pointer, copy up first key of right leaf (`W new_leaf`). On internal overflow (5 keys): left keeps 2, middle moves up, new right gets 2 + children (`W new_node`). On root split: create new root with 1 key (`W new_root`).
   - **Range Scan (`S lo hi`):** Traverse to leaf for `lo`, count keys in `[lo, hi]`, follow `next_leaf` with `R next_leaf` if all keys in current leaf are `<= hi`, stop at first key `> hi`.
   - **Lazy Delete:** `R` internal nodes, `W` leaf if found else `R` leaf. No borrowing or merging.
   - Verify against `idx_tiny_btree.ops`:
     - Structure line: `btree,3,9,5,1,1,8,56`
     - `--dump` output must match `expected/` line-by-line.
4. **Unit & Integration Tests (`test_clock_btree.cpp`)**
   - Write GoogleTest suites for `Clock`, `BPlusTree` splits/range scans/deletes, and full AddressSanitizer checks on `./index_sim`.

---

## 5. Shared Report Division (Part 5 — 25 Marks, 1/3 Each)

Each member writes their designated sections in `report/` and reviews the full 4–5 page document:

- **Misbah:**
  - Full 48-run results table (hits, misses, hit ratio, write-backs).
  - Policy analysis paragraphs for **LRU** and **LRU-2**.
  - Client 1 Recommendation: **Edge Device** (32 frames: `zipf_reads`, `idx_point`) + cost analysis.
- **Ahmad:**
  - All 3+ graphs (hit ratio by policy, hash vs. B+Tree on `idx_point`, etc.).
  - Policy analysis paragraph for **ARC** + **Extendible Hash** performance notes.
  - Client 2 Recommendation: **Fast-Lookup Application** (128 frames: `zipf_reads`, `mixed`, `idx_point`) + cost analysis.
- **Raja Hamza:**
  - Policy analysis paragraph for **Clock** + **Extendible Hash vs. B+Tree** comparison paragraph.
  - Client 3 Recommendation: **Analytics User** (128 frames: `scan_pollution`, `idx_range`) + cost analysis.
  - Simulation limitations paragraph & final report formatting/proofreading.

---

## 6. 3-Week Execution Schedule

| Days | Misbah | Ahmad | Raja Hamza |
| :--- | :--- | :--- | :--- |
| **1–2** | Setup repo, CMake, `Policy` interface, `BufferPool`, `LRU`, pass `tiny.trace` | Trace `ARC` (`T1,T2,B1,B2`) on paper for `tiny.trace` & design `ARC` | Implement `Clock`, pass `tiny.trace`, design `index_base.h` |
| **3–5** | Implement `LRU-2`, pass `tiny.trace`, write `BufferPool`/`LRU`/`LRU-2` tests | Implement `ARC`, pass `tiny.trace`, write `ARC` tests | Implement `./index_sim` CLI & start `BPlusTree` (`Get`, `Insert`) |
| **6–9** | Code review PRs, refine `BufferPool` for index integration | Implement `ExtendibleHash`, match `idx_tiny_hash` `--dump` | Implement `BPlusTree` leaf & internal splits |
| **10** | **Mid-Project Review:** Demo Parts 1 & 2 passing under ASan | **Mid-Project Review:** Demo `ARC` & `ExtendibleHash` progress | **Mid-Project Review:** Demo `Clock` & `BPlusTree` progress |
| **11–16** | Build `run_experiments.py` & verify all `./sim` runs | Finalize `ExtendibleHash` tests & integrate with `index_sim` | Finish `BPlusTree` (`Range Scan`, `Lazy Delete`), match `idx_tiny_btree` `--dump` |
| **17–20** | Run all 48 experiments, draft Edge Device & LRU/LRU-2 report sections | Generate graphs, draft Fast-Lookup & ARC report sections | Draft Clock, Index Comparison, Analytics Client & Limitations sections |
| **21** | **Final ASan check, merge final report, Viva Prep** | **Viva Prep** | **Viva Prep** |

---

## 7. Viva Preparation Checklist

Remember: **Every member must be able to explain every policy and both indexes.** Before Day 21, hold a 1-hour team walkthrough where:
- **Misbah** walks Ahmad & Raja Hamza through `BufferPool`, `LRU`, and `LRU-2`.
- **Ahmad** walks Misbah & Raja Hamza through `ARC` and `ExtendibleHash`.
- **Raja Hamza** walks Misbah & Ahmad through `Clock`, `BPlusTree`, and `index_sim`.