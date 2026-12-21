#include <gtest/gtest.h>

#include "bplus_tree.h"
#include "clock_policy.h"
#include "index_base.h"
#include "trace_reader.h"

#include <fstream>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>

#ifndef PROJECT_SOURCE_DIR
#define PROJECT_SOURCE_DIR "."
#endif

namespace {

using pageforge::AccessType;
using pageforge::ClockPolicy;
using pageforge::PageId;
using pageforge::TraceReader;

TEST(ClockPolicyTest, FillsFreeFramesInOrderAndEvictsFirstAfterSweep) {
    ClockPolicy clock(3);
    EXPECT_EQ(clock.Size(), 0u);

    clock.RecordAccess(10);
    clock.RecordAccess(20);
    clock.RecordAccess(30);
    EXPECT_EQ(clock.Size(), 3u);

    // All three frames start with reference bit 1.
    // Hand starts at 0, clears 0->1->2, wraps to 0, and evicts frame 0 (page 10).
    PageId victim = clock.Evict();
    EXPECT_EQ(victim, 10);
    clock.Remove(victim);
    EXPECT_EQ(clock.Size(), 2u);

    // New page takes frame 0, hand is at frame 1 (page 20, ref_bit == 0).
    clock.RecordAccess(40);
    EXPECT_EQ(clock.Size(), 3u);

    // Hit page 20 so its ref_bit becomes 1; next victim should be frame 2 (page 30).
    clock.RecordAccess(20);
    EXPECT_EQ(clock.Evict(), 30);
}

TEST(ClockPolicyTest, TinyTraceMatchesExpectedNumbers) {
    const std::string trace_path =
        std::string(PROJECT_SOURCE_DIR) + "/student_traces/traces/tiny.trace";
    const auto entries = TraceReader::ReadFile(trace_path);
    ASSERT_EQ(entries.size(), 24u);

    constexpr std::size_t kFrames = 3;
    ClockPolicy clock(kFrames);
    std::unordered_map<PageId, bool> dirty;

    std::size_t hits = 0;
    std::size_t misses = 0;
    std::size_t evictions = 0;
    std::size_t writebacks = 0;

    for (const auto& entry : entries) {
        const bool is_write = (entry.type == AccessType::Write);
        auto it = dirty.find(entry.page_id);
        if (it != dirty.end()) {
            ++hits;
            if (is_write) {
                it->second = true;
            }
            clock.RecordAccess(entry.page_id);
        } else {
            ++misses;
            if (clock.Size() == kFrames) {
                const PageId victim = clock.Evict();
                ++evictions;
                if (dirty[victim]) {
                    ++writebacks;
                }
                dirty.erase(victim);
                clock.Remove(victim);
            }
            dirty[entry.page_id] = is_write;
            clock.RecordAccess(entry.page_id);
        }
    }

    EXPECT_EQ(hits, 3u);
    EXPECT_EQ(misses, 21u);
    EXPECT_EQ(evictions, 18u);
    EXPECT_EQ(writebacks, 4u);

    const double ratio =
        static_cast<double>(hits) / static_cast<double>(hits + misses);
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(4) << ratio;
    EXPECT_EQ(oss.str(), "0.1250");
}

TEST(ClockPolicyTest, HandlesEdgeCasesGracefully) {
    ClockPolicy empty(3);
    empty.Remove(999); // no-op
    EXPECT_EQ(empty.Size(), 0u);
    EXPECT_THROW(empty.Evict(), std::runtime_error);

    ClockPolicy zero(0);
    EXPECT_THROW(zero.RecordAccess(1), std::runtime_error);
    EXPECT_THROW(zero.Evict(), std::runtime_error);
}

TEST(BPlusTreeTest, InitialStateAndGetOnEmptyRoot) {
    pageforge::BPlusTree tree;
    EXPECT_EQ(tree.StructureLine(), "btree,1,1,0,0,0,0,0");
    EXPECT_EQ(tree.Get(42), false);
    EXPECT_EQ(tree.AccessLog().size(), 1u);
    EXPECT_EQ(tree.AccessLog()[0].page_id, 1);
    EXPECT_EQ(tree.AccessLog()[0].type, AccessType::Read);
    EXPECT_EQ(tree.StructureLine(), "btree,1,1,0,0,0,0,1");
}

TEST(BPlusTreeTest, InsertWithoutSplitAndDuplicateHandling) {
    pageforge::BPlusTree tree;
    tree.Insert(10);
    tree.Insert(5);
    tree.Insert(20);
    tree.Insert(10); // duplicate key: still W leaf, no duplicate stored
    tree.Insert(15);

    EXPECT_EQ(tree.Get(5), true);
    EXPECT_EQ(tree.Get(10), true);
    EXPECT_EQ(tree.Get(15), true);
    EXPECT_EQ(tree.Get(20), true);
    EXPECT_EQ(tree.Get(99), false);

    // 5 inserts (each 1 W on page 1) + 5 gets (each 1 R on page 1) = 10 accesses, 4 gets_found
    EXPECT_EQ(tree.StructureLine(), "btree,1,1,0,0,4,0,10");
}

TEST(BPlusTreeTest, LeafInternalAndRootSplitsMaintainSortedKeys) {
    pageforge::BPlusTree tree;
    for (int k = 1; k <= 17; ++k) {
        tree.Insert(k);
    }

    const auto stats = tree.GetStats();
    EXPECT_EQ(stats.height, 3u);
    EXPECT_EQ(stats.nodes, 9u);
    EXPECT_EQ(stats.leaf_splits, 5u);
    EXPECT_EQ(stats.internal_splits, 1u);

    for (int k = 1; k <= 17; ++k) {
        EXPECT_EQ(tree.Get(k), true);
    }
    EXPECT_EQ(tree.Get(0), false);
    EXPECT_EQ(tree.Get(18), false);
}

TEST(BPlusTreeTest, RangeScanAcrossLeavesAndLazyDelete) {
    pageforge::BPlusTree tree;
    for (int k = 1; k <= 17; ++k) {
        tree.Insert(k);
    }

    EXPECT_EQ(tree.RangeScan(5, 12), 8u);
    EXPECT_EQ(tree.RangeScan(100, 200), 0u);
    EXPECT_EQ(tree.RangeScan(12, 5), 0u);

    // Lazy delete: found -> W, missing -> R
    const std::size_t before_del = tree.AccessLog().size();
    EXPECT_EQ(tree.Delete(6), true);
    EXPECT_EQ(tree.AccessLog().back().type, AccessType::Write);
    EXPECT_EQ(tree.Get(6), false);

    const std::size_t before_miss = tree.AccessLog().size();
    EXPECT_EQ(tree.Delete(6), false);
    EXPECT_EQ(tree.AccessLog().back().type, AccessType::Read);
    EXPECT_EQ(tree.AccessLog().size() > before_del, true);
    EXPECT_EQ(tree.AccessLog().size() > before_miss, true);

    // Range scan after deleting 6 should count 7 keys in [5, 12]
    EXPECT_EQ(tree.RangeScan(5, 12), 7u);
}

TEST(BPlusTreeTest, ReverseOrderInsertsMaintainFullRange) {
    pageforge::BPlusTree tree;
    for (int k = 30; k >= 1; --k) {
        tree.Insert(k);
    }

    for (int k = 1; k <= 30; ++k) {
        EXPECT_EQ(tree.Get(k), true);
    }
    EXPECT_EQ(tree.RangeScan(1, 30), 30u);
}

TEST(BPlusTreeTest, TinyBTreeOpsMatchesExpectedDumpAndStructure) {
    const std::string ops_path =
        std::string(PROJECT_SOURCE_DIR) + "/student_traces/traces/idx_tiny_btree.ops";
    const std::string exp_path =
        std::string(PROJECT_SOURCE_DIR) + "/student_traces/expected/idx_tiny_btree_page_accesses.txt";

    std::ifstream ops_in(ops_path);
    ASSERT_EQ(ops_in.good(), true);

    pageforge::BPlusTree tree;
    std::string line;
    while (std::getline(ops_in, line)) {
        if (line.empty() || line[0] == '#') {
            continue;
        }
        std::istringstream iss(line);
        char op = '\0';
        iss >> op;
        if (op == 'I') {
            int k = 0;
            iss >> k;
            tree.Insert(k);
        } else if (op == 'G') {
            int k = 0;
            iss >> k;
            tree.Get(k);
        } else if (op == 'D') {
            int k = 0;
            iss >> k;
            tree.Delete(k);
        } else if (op == 'S') {
            int lo = 0;
            int hi = 0;
            iss >> lo >> hi;
            tree.RangeScan(lo, hi);
        }
    }

    EXPECT_EQ(tree.StructureLine(), "btree,3,9,5,1,1,8,56");

    std::ifstream exp_in(exp_path);
    ASSERT_EQ(exp_in.good(), true);
    std::vector<std::string> expected;
    while (std::getline(exp_in, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        if (line.empty() || line[0] == '#') {
            continue;
        }
        expected.push_back(line);
    }

    const auto& log = tree.AccessLog();
    ASSERT_EQ(log.size(), expected.size());
    for (std::size_t i = 0; i < log.size(); ++i) {
        EXPECT_EQ(pageforge::PageAccessLogger::FormatEntry(log[i]), expected[i]);
    }
}

} // namespace
