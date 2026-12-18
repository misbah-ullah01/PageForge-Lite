#pragma once

#include "trace_reader.h"

#include <cstddef>
#include <ostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace pageforge {

/**
 * Supported operations in an index operations (.ops) file.
 */
enum class IndexOpType {
    Insert,    // I <key>
    Get,       // G <key>
    Delete,    // D <key>
    RangeScan  // S <lo> <hi> (B+tree only)
};

/**
 * Parsed index operation from an .ops file.
 */
struct IndexOp {
    IndexOpType type;
    int key = 0; // key for I/G/D, or lo for S
    int hi = 0;  // hi for S
};

/**
 * Lightweight page-access logger that records (PageId, AccessType) touches
 * produced by an index so they can be replayed through BufferPool or printed
 * with --dump.
 */
class PageAccessLogger {
public:
    void Record(PageId page_id, AccessType type) {
        entries_.push_back(TraceEntry{page_id, type});
    }

    const std::vector<TraceEntry>& Entries() const { return entries_; }
    void Clear() { entries_.clear(); }
    std::size_t Count() const { return entries_.size(); }

    static std::string FormatEntry(const TraceEntry& entry) {
        return std::to_string(entry.page_id) + " " +
               (entry.type == AccessType::Write ? "W" : "R");
    }

    static void Dump(const std::vector<TraceEntry>& entries, std::ostream& out) {
        for (const auto& entry : entries) {
            out << FormatEntry(entry) << '\n';
        }
    }

private:
    std::vector<TraceEntry> entries_;
};

/**
 * Common interface for in-memory indexes (such as BPlusTree) that emit
 * BufferPool-compatible page-access streams.
 */
class IndexBase {
public:
    virtual ~IndexBase() = default;

    virtual bool Get(int key) = 0;
    virtual void Insert(int key) = 0;
    virtual bool Delete(int key) = 0;

    virtual std::size_t RangeScan(int /*lo*/, int /*hi*/) {
        throw std::runtime_error("RangeScan is not supported by this index");
    }

    virtual const std::vector<TraceEntry>& AccessLog() const = 0;
    virtual void ClearAccessLog() = 0;
    virtual std::string StructureLine() const = 0;
};

} // namespace pageforge
