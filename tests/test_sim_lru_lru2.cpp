#include <gtest/gtest.h>

#include <sstream>
#include <stdexcept>
#include <string>

#include "trace_reader.h"

using pageforge::AccessType;
using pageforge::TraceEntry;
using pageforge::TraceReader;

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
    const std::string tiny_path =
        std::string(PROJECT_SOURCE_DIR) + "/student_traces/traces/tiny.trace";
    const auto entries = TraceReader::ReadFile(tiny_path);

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
