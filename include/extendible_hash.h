#pragma once

#include "trace_reader.h"

#include <cstddef>
#include <string>
#include <vector>

namespace pageforge {

/**
 * In-memory Extendible Hash Index that emits BufferPool-compatible
 * page-access traces (page_id, Read/Write) for every operation.
 *
 * Rules:
 * - Bucket capacity: 4 keys.
 * - hash(k) = k, using the low global_depth bits to index the directory.
 * - Initial state: directory on page 0, global_depth = 1,
 *   buckets on pages 1 and 2 with local_depth = 1, next_page_id = 3.
 */
class ExtendibleHash {
public:
    static constexpr std::size_t kBucketCapacity = 4;

    struct Stats {
        std::size_t global_depth = 1;
        std::size_t num_buckets = 2;
        std::size_t splits = 0;
        std::size_t doublings = 0;
        std::size_t gets_found = 0;
        std::size_t total_accesses = 0;
    };

    ExtendibleHash();

    bool Get(int key);
    void Insert(int key);
    bool Delete(int key);

    const std::vector<TraceEntry>& AccessLog() const { return access_log_; }
    void ClearAccessLog() { access_log_.clear(); }

    Stats GetStats() const;
    std::string StructureLine() const;

private:
    struct Bucket {
        PageId page_id;
        std::size_t local_depth;
        std::vector<int> keys;
    };

    std::size_t global_depth_;
    PageId next_page_id_;
    std::vector<std::size_t> directory_; // maps hash_idx -> index in buckets_
    std::vector<Bucket> buckets_;
    std::vector<TraceEntry> access_log_;

    std::size_t splits_ = 0;
    std::size_t doublings_ = 0;
    std::size_t gets_found_ = 0;

    std::size_t DirectoryIndex(int key) const;
    void RecordPageAccess(PageId page_id, AccessType type);
    void SplitBucket(std::size_t bucket_idx);
};

} // namespace pageforge
