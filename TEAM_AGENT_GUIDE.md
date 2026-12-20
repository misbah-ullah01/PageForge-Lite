# TEAM_AGENT_GUIDE.md — Collaboration & AI Agent Reference

> **Purpose:** This file is the single source of truth for **team members and their AI coding assistants** working on `PageForge-Lite`. Read this file completely before creating, editing, or deleting any file in the repository.

---

## 1. Strict File Ownership Boundaries

Individual grades depend on **clean Git history and non-overlapping ownership**.  
**AI Agents MUST ONLY edit files owned by the teammate they are assisting.**  
Do **NOT** implement, overwrite, or refactor another member's files unless explicitly merging a reviewed PR.

### Misbah Ullah (DO NOT EDIT if you are assisting Ahmad or Raja Hamza)
- **Status:** All assigned implementation modules complete (`CMakeLists.txt`, `Policy`, `TraceReader`, `BufferPool`, `LRU`, `LRU-2`, `./sim`, unit tests, and `run_experiments.py`).
- **Owned Files:**
  - `CMakeLists.txt` *(Implemented — auto-detects new `.cpp` files)*
  - `include/policy.h` *(Implemented)*
  - `include/trace_reader.h`, `src/trace_reader.cpp` *(Implemented)*
  - `include/buffer_pool.h`, `src/buffer_pool.cpp` *(Implemented — exposes `Access(PageId, AccessType)`, `Access(PageId, char)`, `RunTrace`, `Stats`, `FormatSummary`)*
  - `include/lru_policy.h`, `src/lru_policy.cpp` *(Implemented — verified `tiny.trace`: `lru,3,4,20,17,4,0.1667`)*
  - `include/lru2_policy.h`, `src/lru2_policy.cpp` *(Implemented — verified `tiny.trace`: `lru2,3,9,15,12,3,0.3750`)*
  - `src/sim_main.cpp` *(Implemented — wires `lru`, `lru2`, `arc`, and auto-enables `clock` via `__has_include("clock_policy.h")` once Raja Hamza adds `clock_policy.h/.cpp`)*
  - `tests/test_sim_lru_lru2.cpp` *(Implemented — full GoogleTest suite for TraceReader, BufferPool, LRU, LRU-2, and ARC integration)*
  - `scripts/run_experiments.py` *(Implemented — runs all 48 experiments and exports `report/results.csv` compatible with `scripts/plot_graphs.py`)*
- **Branches:** `misbah/core-simulator`, `misbah/lru-lru2`, `misbah/experiment-runner`

### Ahmad (Owned strictly by Ahmad)
- **Owned Files:**
  - `include/arc_policy.h`, `src/arc_policy.cpp`
  - `include/extendible_hash.h`, `src/extendible_hash.cpp`
  - `tests/test_arc_hash.cpp`
  - `scripts/plot_graphs.py`
- **Branches:** `ahmad/arc-policy`, `ahmad/extendible-hash`, `ahmad/report-graphs`
- **Verification Targets:**
  - `tiny.trace` (3 frames, `arc`): `arc,3,6,18,15,4,0.2500`
  - `idx_tiny_hash.ops`: structure line `hash,3,4,2,2,1,30` and `--dump` matching `student_traces/expected/idx_tiny_hash_page_accesses.txt` line-by-line.

### Raja Hamza (Owned strictly by Raja Hamza)
- **Owned Files:**
  - `include/clock_policy.h`, `src/clock_policy.cpp`
  - `include/index_base.h`
  - `include/bplus_tree.h`, `src/bplus_tree.cpp`
  - `src/index_sim_main.cpp`
  - `tests/test_clock_btree.cpp`
- **Branches:** `hamza/clock-policy`, `hamza/index-sim-cli`, `hamza/bplus-tree`
- **Verification Targets:**
  - `tiny.trace` (3 frames, `clock`): `clock,3,3,21,18,4,0.1250`
  - `idx_tiny_btree.ops`: structure line `btree,3,9,5,1,1,8,56` and `--dump` matching `student_traces/expected/idx_tiny_btree_page_accesses.txt` line-by-line.

---

## 2. Core Interfaces Already Implemented (by Misbah)

### `include/policy.h`
All replacement policies (`LRUPolicy`, `LRU2Policy`, `ClockPolicy`, `ARCPolicy`) MUST inherit from `pageforge::Policy`:

```cpp
namespace pageforge {

using PageId = int;

class Policy {
public:
    virtual ~Policy() = default;

    // Called on every access to a resident page, and when a page is loaded.
    virtual void RecordAccess(PageId page) = 0;

    // Called when the pool is full and a victim must be chosen.
    // Returns the victim PageId.
    virtual PageId Evict() = 0;

    // Forgets a page that was evicted from the buffer pool.
    virtual void Remove(PageId page) = 0;

    // Number of pages the policy currently tracks as resident.
    virtual std::size_t Size() const = 0;
};

} // namespace pageforge
```

#### Important Notes for Policy Implementers
1. **Clock (`Raja Hamza`):** Construct with `explicit ClockPolicy(std::size_t capacity)`. Free frames are filled in order `0, 1, 2, ...`. Hand starts at `0`. `Evict()` sweeps until finding a frame with `ref_bit == 0`, returns that page, and leaves the slot ready for the next loaded page (advancing hand by 1 past the replaced slot).
2. **ARC (`Ahmad`):** Construct with `explicit ARCPolicy(std::size_t capacity)`. Keep `p` as `double` (`0.0` initially). Maintain `T1`, `T2` (resident) and `B1`, `B2` (ghost). Because `BufferPool` calls `Evict()` on a miss when full and `Remove(victim)` + `RecordAccess(new_page)` afterward, coordinate carefully so ghost-list hits (`B1`/`B2`) update `p` properly when `BufferPool` queries/updates the policy! *(Note: `Policy` also provides an optional virtual hook `OnMiss(PageId page)` with a default no-op implementation so ARC can inspect `B1`/`B2` and adjust `p` before `Evict()` without changing the `BufferPool` main loop!)*

### `include/trace_reader.h`
```cpp
namespace pageforge {

enum class AccessType { Read, Write };

struct TraceEntry {
    PageId page_id;
    AccessType type;
};

class TraceReader {
public:
    static std::vector<TraceEntry> ReadFile(const std::string& filepath);
};

} // namespace pageforge
```
- Parses `<page_id> <R|W>` lines.
- Ignores blank lines and lines starting with `#`.
- Throws `std::runtime_error` on missing file or malformed lines.

---

## 3. Rules for All Contributors & Agents
1. **Update this public guide (`TEAM_AGENT_GUIDE.md`) as you work:** Whenever you or your AI agent implements, updates, or finishes a module, update **only your own section** in Section 1 above (mark files as `Implemented` / `In Progress` and note any public interface details teammates need). **Never edit another member's section or owned files.**
2. **Never hardcode test outputs** — every number must come from the actual data structures and algorithms specified in `docs/project_description.docx`.
3. **C++17, STL, and GoogleTest only** — no external third-party libraries.
4. **Never push directly to `main`** — use your assigned feature branch and open a PR.
5. **Conventional commits:** `feat(<scope>): ...`, `fix(<scope>): ...`, `test(<scope>): ...`, `docs: ...`, `build: ...`, `chore: ...`.
6. **Memory safety:** Code must compile cleanly with `-Wall -Wextra` and run clean under AddressSanitizer (`-DENABLE_ASAN=ON`).
