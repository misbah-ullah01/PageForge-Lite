# PageForge Lite — Experimental Evaluation & Architecture Report

**Course:** Advanced DBMS  
**Team:** Misbah, Ahmad, Raja Hamza  

---

## 1. Complete 48-Run Experimental Results

All 48 experiments were executed at **32** and **128** frames across the three buffer-pool traces (`zipf_reads`, `scan_pollution`, `mixed`) and the three index workloads (`idx_point` on Extendible Hash and B+Tree, and `idx_range` on B+Tree) using `scripts/run_experiments.py`.

| Trace / Workload | Index | Frames | Policy | Hits | Misses | Evictions | Write-backs | Hit Ratio |
| :--- | :--- | :---: | :--- | ---: | ---: | ---: | ---: | ---: |
| `zipf_reads` | none | 32 | LRU | 2,350 | 2,650 | 2,618 | 0 | 0.4700 |
| `zipf_reads` | none | 32 | Clock | 2,249 | 2,751 | 2,719 | 0 | 0.4498 |
| `zipf_reads` | none | 32 | LRU-2 | 2,859 | 2,141 | 2,109 | 0 | 0.5718 |
| `zipf_reads` | none | 32 | ARC | 2,771 | 2,229 | 2,197 | 0 | 0.5542 |
| `zipf_reads` | none | 128 | LRU | 3,616 | 1,384 | 1,256 | 0 | 0.7232 |
| `zipf_reads` | none | 128 | Clock | 3,565 | 1,435 | 1,307 | 0 | 0.7130 |
| `zipf_reads` | none | 128 | LRU-2 | 3,803 | 1,197 | 1,069 | 0 | 0.7606 |
| `zipf_reads` | none | 128 | ARC | 3,705 | 1,295 | 1,167 | 0 | 0.7410 |
| `scan_pollution` | none | 32 | LRU | 850 | 1,650 | 1,618 | 0 | 0.3400 |
| `scan_pollution` | none | 32 | Clock | 850 | 1,650 | 1,618 | 0 | 0.3400 |
| `scan_pollution` | none | 32 | LRU-2 | 970 | 1,530 | 1,498 | 0 | 0.3880 |
| `scan_pollution` | none | 32 | ARC | 970 | 1,530 | 1,498 | 0 | 0.3880 |
| `scan_pollution` | none | 128 | LRU | 850 | 1,650 | 1,522 | 0 | 0.3400 |
| `scan_pollution` | none | 128 | Clock | 850 | 1,650 | 1,522 | 0 | 0.3400 |
| `scan_pollution` | none | 128 | LRU-2 | 970 | 1,530 | 1,402 | 0 | 0.3880 |
| `scan_pollution` | none | 128 | ARC | 970 | 1,530 | 1,402 | 0 | 0.3880 |
| `mixed` | none | 32 | LRU | 1,711 | 3,789 | 3,757 | 326 | 0.3111 |
| `mixed` | none | 32 | Clock | 1,663 | 3,837 | 3,805 | 331 | 0.3024 |
| `mixed` | none | 32 | LRU-2 | 2,277 | 3,223 | 3,191 | 162 | 0.4140 |
| `mixed` | none | 32 | ARC | 2,175 | 3,325 | 3,293 | 208 | 0.3955 |
| `mixed` | none | 128 | LRU | 2,475 | 3,025 | 2,897 | 205 | 0.4500 |
| `mixed` | none | 128 | Clock | 2,394 | 3,106 | 2,978 | 251 | 0.4353 |
| `mixed` | none | 128 | LRU-2 | 2,872 | 2,628 | 2,500 | 88 | 0.5222 |
| `mixed` | none | 128 | ARC | 2,772 | 2,728 | 2,600 | 173 | 0.5040 |
| `idx_point` | Extendible Hash | 32 | LRU | 9,780 | 5,052 | 5,020 | 2,347 | 0.6594 |
| `idx_point` | Extendible Hash | 32 | Clock | 9,717 | 5,115 | 5,083 | 2,347 | 0.6551 |
| `idx_point` | Extendible Hash | 32 | LRU-2 | 9,398 | 5,434 | 5,402 | 2,653 | 0.6336 |
| `idx_point` | Extendible Hash | 32 | ARC | 10,082 | 4,750 | 4,718 | 2,342 | 0.6797 |
| `idx_point` | Extendible Hash | 128 | LRU | 11,299 | 3,533 | 3,405 | 1,753 | 0.7618 |
| `idx_point` | Extendible Hash | 128 | Clock | 11,265 | 3,567 | 3,439 | 1,753 | 0.7595 |
| `idx_point` | Extendible Hash | 128 | LRU-2 | 10,445 | 4,387 | 4,259 | 1,883 | 0.7042 |
| `idx_point` | Extendible Hash | 128 | ARC | 11,452 | 3,380 | 3,252 | 1,734 | 0.7721 |
| `idx_point` | B+Tree | 32 | LRU | 18,057 | 18,602 | 18,570 | 3,541 | 0.4926 |
| `idx_point` | B+Tree | 32 | Clock | 17,351 | 19,308 | 19,276 | 3,550 | 0.4733 |
| `idx_point` | B+Tree | 32 | LRU-2 | 15,240 | 21,419 | 21,387 | 3,316 | 0.4157 |
| `idx_point` | B+Tree | 32 | ARC | 21,002 | 15,657 | 15,625 | 3,487 | 0.5729 |
| `idx_point` | B+Tree | 128 | LRU | 27,202 | 9,457 | 9,329 | 2,769 | 0.7420 |
| `idx_point` | B+Tree | 128 | Clock | 26,831 | 9,828 | 9,700 | 2,797 | 0.7319 |
| `idx_point` | B+Tree | 128 | LRU-2 | 19,650 | 17,009 | 16,881 | 2,437 | 0.5360 |
| `idx_point` | B+Tree | 128 | ARC | 28,441 | 8,218 | 8,090 | 2,700 | 0.7758 |
| `idx_range` | B+Tree | 32 | LRU | 12,196 | 14,009 | 13,977 | 3,542 | 0.4654 |
| `idx_range` | B+Tree | 32 | Clock | 11,766 | 14,439 | 14,407 | 3,551 | 0.4490 |
| `idx_range` | B+Tree | 32 | LRU-2 | 10,503 | 15,702 | 15,670 | 3,316 | 0.4008 |
| `idx_range` | B+Tree | 32 | ARC | 14,109 | 12,096 | 12,064 | 3,487 | 0.5384 |
| `idx_range` | B+Tree | 128 | LRU | 17,933 | 8,272 | 8,144 | 2,771 | 0.6843 |
| `idx_range` | B+Tree | 128 | Clock | 17,626 | 8,579 | 8,451 | 2,801 | 0.6726 |
| `idx_range` | B+Tree | 128 | LRU-2 | 13,819 | 12,386 | 12,258 | 2,435 | 0.5273 |
| `idx_range` | B+Tree | 128 | ARC | 19,106 | 7,099 | 6,971 | 2,702 | 0.7291 |

---

## 2. Visual Comparisons

![Hit Rate by Policy and Workload](figures/hit_rates.png)

![Evictions by Policy and Workload](figures/evictions.png)

![Extendible Hash vs. B+Tree on idx_point](figures/hash_vs_btree_idx_point.png)

---

## 3. Policy Performance Analysis

**LRU:** LRU performs competitively on pure recency and tree-traversal workloads (`0.7232` on `zipf_reads` at 128 frames; `0.7420` on `idx_point` B+Tree at 128 frames) because the root and upper internal levels of the B+Tree—as well as the hash directory page—are touched on every lookup and therefore stay near the MRU end. However, LRU loses badly to frequency-aware policies whenever **scan pollution** occurs: on `scan_pollution`, the 300-page sequential scan fills the entire pool with pages that are read once and never used again, flushing all 30 hot pages and dropping the hit ratio to `0.3400` even at 128 frames. On `mixed`, the trailing 60-page scan similarly degrades LRU (`0.3111` at 32 frames, `0.4500` at 128 frames).

**Clock:** Clock approximates LRU using a single reference bit per frame, so it shares LRU's strengths and weaknesses while trading slightly lower recency precision for minimal overhead. On `idx_point` at 128 frames, Clock nearly matches LRU (`0.7595` vs. `0.7618` on Hash; `0.7319` vs. `0.7420` on B+Tree) because hot directory and upper B+Tree pages keep their reference bits set to `1` and survive the clock hand's sweep. On `scan_pollution`, Clock suffers the exact same scan-pollution collapse as LRU (`0.3400` at both 32 and 128 frames), because every newly scanned page enters with reference bit `1` and displaces older hot pages once the hand sweeps past them.

**LRU-2:** LRU-2 excels on skewed trace workloads (`0.5718` / `0.7606` on `zipf_reads`, `0.3880` on `scan_pollution`, and `0.4140` / `0.5222` on `mixed`, where it also achieves the lowest write-backs: `162` and `88`). Because pages with fewer than two accesses are evicted first, a page that is read once during a sequential scan and then forgotten is evicted immediately without displacing the 30 hot pages that already have two recent timestamps. Conversely, LRU-2 loses on `idx_point` and `idx_range` (`0.4157` and `0.4008` on B+Tree at 32 frames) because during the 2,000-insert build phase, newly created or split pages start with `< 2` accesses and are evicted prematurely before they can accumulate a second access, hurting recency-driven tree traversals.

**ARC:** ARC is the strongest all-around policy across all six workloads and dominates every index experiment (`0.6797` / `0.7721` on Hash `idx_point`; `0.5729` / `0.7758` on B+Tree `idx_point`; `0.5384` / `0.7291` on B+Tree `idx_range`). Its split between $T_1$ (recency, one-time accesses) and $T_2$ (frequency, pages accessed at least twice), combined with ghost lists $B_1$ and $B_2$ that continuously adapt the target split $p$, allows ARC to isolate one-off sequential scan pages in $T_1$ while keeping the B+Tree root, upper internal nodes, and hot skewed leaves protected in $T_2$. As a result, ARC resists scan pollution (`0.3880` on `scan_pollution`, tying LRU-2) without sacrificing recency during index construction and point lookups.

---

## 4. Index Comparison: Extendible Hash vs. B+Tree

On `idx_point` (2,000 inserts followed by 4,000 point lookups), **Extendible Hash** creates **711 total pages** (1 directory page + 710 bucket pages at global depth 12) and generates **14,832 total page accesses**, whereas **B+Tree** creates **936 total pages** (height 6, 681 leaf splits, 249 internal splits) and generates **36,659 total page accesses**—roughly **2.47×** more accesses. Per `Get` lookup, Extendible Hash touches exactly **2 pages** (`R` directory, `R` bucket), while B+Tree must traverse from root to leaf, touching **6 pages** (`R` across 6 levels). Consequently, Hash achieves a higher hit ratio at tight memory (`0.6797` vs. `0.5729` under ARC at 32 frames) because its working set of hot buckets plus a single hot directory page fits more easily. Only the **B+Tree** can answer **range scans** (`S lo hi`) because its keys are stored in sorted order across linked leaf pages, allowing it to locate `lo` in $O(\log N)$ and follow `next_leaf` pointers sequentially (`4,112` keys scanned in `idx_range` across `26,205` total accesses); Extendible Hash scatters keys by hash bits across unrelated buckets and cannot locate or iterate over a sorted key range without scanning every bucket.

---

## 5. Client Recommendations & Cost Analysis

| Client | Frames | Recommended Policy & Index | Reason | Policy Cost (Memory & Per-Access Work) |
| :--- | :---: | :--- | :--- | :--- |
| **Edge Device** | 32 | **Clock** + **Extendible Hash** | With only 32 frames, Hash's 2-access lookups yield `0.6551` hit ratio (`0.6797` with ARC) vs. B+Tree's `0.4733`, and Clock achieves nearly identical hit ratio to LRU (`0.6551` vs. `0.6594`) with minimal RAM and CPU overhead. *(If RAM allows small metadata lists, ARC raises Hash hit ratio to `0.6797`.)* | **Clock:** $O(N)$ fixed array of `N=32` frames (`page_id` + 1-bit `ref_bit`) plus a hash map for lookup; $O(1)$ per hit (sets 1 bit) and $O(N)$ worst-case hand sweep on eviction. **Hash:** 711 pages, 2 accesses per lookup. |
| **Fast-Lookup Application** | 128 | **ARC** + **Extendible Hash** | Achieves the highest point-lookup efficiency (`0.7721` hit ratio with only `14,832` total accesses vs. `36,659` for B+Tree) and adapts automatically between skewed lookups (`zipf_reads`, `0.7410`) and mixed read/write/scan traffic (`mixed`, `0.5040`). | **ARC:** Tracks `c=128` resident pages across $T_1, T_2$ plus up to `c` ghost IDs in $B_1, B_2$ (2× capacity metadata overhead in lists + hash maps); $O(1)$ doubly-linked-list + hash-map updates per access. **Hash:** 2 page touches per lookup. |
| **Analytics User** | 128 | **ARC** + **B+Tree** | Only B+Tree supports range scans (`idx_range`, `4,112` range keys). ARC prevents long sequential scans (`scan_pollution`, `0.3880`) and range-scan leaves (`idx_range`, `0.7291`) from flushing the hot B+Tree root/upper levels and hot skewed keys out of $T_2$. | **ARC:** $2c$ total tracked IDs ($T_1 \cup T_2 \cup B_1 \cup B_2$, up to 256 IDs for `c=128`) and $O(1)$ list-splice operations per access. **B+Tree:** 936 pages (height 6), 6 accesses per point lookup plus 1 `R` per additional leaf during range scans. |

---

## 6. Simulation Limitation

PageForge Lite counts only logical page hits, misses, evictions, and dirty write-backs, **ignoring wall-clock time, disk/SSD I/O latency, and CPU cost**. In a real database, a dirty write-back is significantly more expensive than evicting a clean page, sequential I/O during a range scan or sequential scan is much faster per page than random I/O, and CPU overhead (such as Clock's $O(N)$ sweep vs. ARC's hash-map/list maintenance) affects throughput—none of which are captured by hit ratio alone.
