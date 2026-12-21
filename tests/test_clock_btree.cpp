#include <gtest/gtest.h>

#include <memory>
#include <string>

#include "bplus_tree.h"
#include "buffer_pool.h"
#include "clock_policy.h"
#include "trace_reader.h"

namespace {

std::string TinyTracePath() {
    return std::string(PROJECT_SOURCE_DIR) + "/student_traces/traces/tiny.trace";
}

} // namespace

TEST(ClockPolicyTest, MatchesTinyTrace) {
    const auto trace = pageforge::TraceReader::ReadFile(TinyTracePath());
    pageforge::BufferPool pool(3, std::make_unique<pageforge::ClockPolicy>(3));
    pool.RunTrace(trace);
    EXPECT_EQ(pool.Stats().hits, 3u);
    EXPECT_EQ(pool.Stats().misses, 21u);
    EXPECT_EQ(pool.Stats().evictions, 18u);
    EXPECT_EQ(pool.Stats().writebacks, 4u);
}

TEST(BPlusTreeTest, TinyStructureAndRange) {
    pageforge::BPlusTree tree;
    for (int key = 1; key <= 17; ++key) {
        tree.Insert(key);
    }
    EXPECT_TRUE(tree.Get(9));
    EXPECT_EQ(tree.Range(5, 12), 8u);
    EXPECT_TRUE(tree.Delete(6));
    EXPECT_FALSE(tree.Get(6));
    EXPECT_EQ(tree.StructureLine(),
              "btree,3,9,5,1,1,8,56");
}
