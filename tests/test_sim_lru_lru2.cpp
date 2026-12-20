#include <gtest/gtest.h>

#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>

#include "arc_policy.h"
#include "buffer_pool.h"
#include "lru2_policy.h"
#include "lru_policy.h"
#include "trace_reader.h"

using pageforge::AccessType;
using pageforge::ARCPolicy;
using pageforge::BufferPool;
using pageforge::LRU2Policy;
using pageforge::LRUPolicy;
using pageforge::TraceEntry;
using pageforge::TraceReader;

namespace {

std::string TinyTracePath() {
    return std::string(PROJECT_SOURCE_DIR) + "/student_traces/traces/tiny.trace";
}

} // namespace

TEST(TraceReaderTest, ParsesCommentsBlankLinesAndReadWrite) {
    std::istringstream input(
        "# leading comment\n"
        "\n"
        "   # indented comment\n"
        "1 R\n"
        "2 W\n"
        "  42   R  \n"
    );

    const auto entries = TraceReader::ReadStream(input);
    ASSERT_EQ(entries.size(), 3u);

    EXPECT_EQ(entries[0].page_id, 1);
    EXPECT_EQ(entries[0].type, AccessType::Read);

    EXPECT_EQ(entries[1].page_id, 2);
    EXPECT_EQ(entries[1].type, AccessType::Write);

    EXPECT_EQ(entries[2].page_id, 42);
    EXPECT_EQ(entries[2].type, AccessType::Read);
}

TEST(TraceReaderTest, ThrowsOnInvalidAccessType) {
    std::istringstream input("10 X\n");
    EXPECT_THROW(TraceReader::ReadStream(input), std::runtime_error);
}

TEST(TraceReaderTest, ThrowsOnMissingFile) {
    EXPECT_THROW(TraceReader::ReadFile("nonexistent_trace_file.trace"), std::runtime_error);
}

TEST(TraceReaderTest, ReadsTinyTraceExactCountAndWrites) {
    const auto entries = TraceReader::ReadFile(TinyTracePath());

    ASSERT_EQ(entries.size(), 24u);

    int write_count = 0;
    for (const auto& entry : entries) {
        if (entry.type == AccessType::Write) {
            ++write_count;
        }
    }
    EXPECT_EQ(write_count, 4);
    EXPECT_EQ(entries.front().page_id, 1);
    EXPECT_EQ(entries.front().type, AccessType::Read);
    EXPECT_EQ(entries.back().page_id, 1);
    EXPECT_EQ(entries.back().type, AccessType::Read);
}

TEST(BufferPoolTest, DirtyFlagAndEndOfTraceNotFlushed) {
    BufferPool pool(2, std::make_unique<LRUPolicy>());

    // Load page 1 (clean), page 2 (dirty), write-hit page 1 (now dirty)
    EXPECT_FALSE(pool.Access(1, AccessType::Read));
    EXPECT_FALSE(pool.Access(2, AccessType::Write));
    EXPECT_TRUE(pool.Access(1, AccessType::Write));

    EXPECT_TRUE(pool.IsDirty(1));
    EXPECT_TRUE(pool.IsDirty(2));
    EXPECT_EQ(pool.Stats().writebacks, 0u);

    // Load page 3 -> evicts page 2 (LRU, dirty) -> 1 writeback; page 1 remains dirty (not flushed)
    EXPECT_FALSE(pool.Access(3, AccessType::Read));
    EXPECT_EQ(pool.Stats().hits, 1u);
    EXPECT_EQ(pool.Stats().misses, 3u);
    EXPECT_EQ(pool.Stats().evictions, 1u);
    EXPECT_EQ(pool.Stats().writebacks, 1u);
    EXPECT_TRUE(pool.IsDirty(1));
    EXPECT_FALSE(pool.IsDirty(3));
}

TEST(BufferPoolTest, RejectsInvalidCapacityOrNullPolicy) {
    EXPECT_THROW(BufferPool(0, std::make_unique<LRUPolicy>()), std::invalid_argument);
    EXPECT_THROW(BufferPool(2, nullptr), std::invalid_argument);
}

TEST(LRUPolicyTest, MatchesTinyTraceExactExpectedResults) {
    const auto trace = TraceReader::ReadFile(TinyTracePath());
    BufferPool pool(3, std::make_unique<LRUPolicy>());
    pool.RunTrace(trace);

    EXPECT_EQ(pool.Stats().hits, 4u);
    EXPECT_EQ(pool.Stats().misses, 20u);
    EXPECT_EQ(pool.Stats().evictions, 17u);
    EXPECT_EQ(pool.Stats().writebacks, 4u);
    EXPECT_EQ(pool.FormatSummary("lru"), "lru,3,4,20,17,4,0.1667");
}

TEST(LRU2PolicyTest, MatchesTinyTraceExactExpectedResults) {
    const auto trace = TraceReader::ReadFile(TinyTracePath());
    BufferPool pool(3, std::make_unique<LRU2Policy>());
    pool.RunTrace(trace);

    EXPECT_EQ(pool.Stats().hits, 9u);
    EXPECT_EQ(pool.Stats().misses, 15u);
    EXPECT_EQ(pool.Stats().evictions, 12u);
    EXPECT_EQ(pool.Stats().writebacks, 3u);
    EXPECT_EQ(pool.FormatSummary("lru2"), "lru2,3,9,15,12,3,0.3750");
}

TEST(LRU2PolicyTest, SingleAccessPagesEvictedBeforeMultiAccessAndHistoryDeleted) {
    LRU2Policy policy;

    // Page 0 accessed at t=0, t=2 (2 accesses; 2nd-most-recent = 0)
    // Page 1 accessed at t=1 (1 access; 1st access = 1)
    // Page 2 accessed at t=3 (1 access; 1st access = 3)
    policy.RecordAccess(0);
    policy.RecordAccess(1);
    policy.RecordAccess(0);
    policy.RecordAccess(2);

    // Page 1 and Page 2 both have < 2 accesses; Page 1 had earlier first access (t=1 < t=3)
    EXPECT_EQ(policy.Evict(), 1);
    policy.Remove(1);

    // Next victim is Page 2 (still < 2 accesses), even though Page 0's oldest timestamp is 0
    EXPECT_EQ(policy.Evict(), 2);
    policy.Remove(2);

    // Re-inserting Page 1 starts fresh with 1 access (old history was deleted on eviction)
    policy.RecordAccess(1);
    EXPECT_EQ(policy.Evict(), 1);
}

TEST(BufferPoolIntegrationTest, ARCMatchesTinyTraceThroughBufferPool) {
    const auto trace = TraceReader::ReadFile(TinyTracePath());
    BufferPool pool(3, std::make_unique<ARCPolicy>(3));
    pool.RunTrace(trace);

    EXPECT_EQ(pool.Stats().hits, 6u);
    EXPECT_EQ(pool.Stats().misses, 18u);
    EXPECT_EQ(pool.Stats().evictions, 15u);
    EXPECT_EQ(pool.Stats().writebacks, 4u);
    EXPECT_EQ(pool.FormatSummary("arc"), "arc,3,6,18,15,4,0.2500");
}
