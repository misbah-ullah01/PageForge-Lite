#include <gtest/gtest.h>

#include "bplus_tree.h"
#include "clock_policy.h"
#include "trace_reader.h"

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

} // namespace
