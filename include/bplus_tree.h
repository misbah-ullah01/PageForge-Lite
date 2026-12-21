#pragma once

#include "index_base.h"

#include <cstddef>
#include <limits>
#include <string>
#include <vector>

namespace pageforge {

/**
 * In-memory B+Tree index (order / max keys per node = 4) that emits
 * BufferPool-compatible page-access traces (page_id, Read/Write).
 *
 * Rules:
 * - Node holds at most 4 keys; child index = count of keys <= k.
 * - Initial state: empty root leaf on page 1, next_page_id = 2, height = 1.
 */
class BPlusTree : public IndexBase {
public:
    static constexpr std::size_t kMaxKeys = 4;

    struct Stats {
        std::size_t height = 1;
        std::size_t nodes = 1;
        std::size_t leaf_splits = 0;
        std::size_t internal_splits = 0;
        std::size_t gets_found = 0;
        std::size_t range_keys = 0;
        std::size_t total_accesses = 0;
    };

    BPlusTree();

    bool Get(int key) override;
    void Insert(int key) override;
    bool Delete(int key) override;
    std::size_t RangeScan(int lo, int hi) override;

    const std::vector<TraceEntry>& AccessLog() const override { return logger_.Entries(); }
    void ClearAccessLog() override { logger_.Clear(); }

    Stats GetStats() const;
    std::string StructureLine() const override;

private:
    static constexpr std::size_t kInvalidIndex = std::numeric_limits<std::size_t>::max();

    struct Node {
        PageId page_id = 0;
        bool is_leaf = true;
        std::vector<int> keys;
        std::vector<std::size_t> children;
        std::size_t next_leaf = kInvalidIndex;
    };

    std::vector<Node> nodes_;
    std::size_t root_idx_ = 0;
    PageId next_page_id_ = 2;
    std::size_t height_ = 1;

    std::size_t leaf_splits_ = 0;
    std::size_t internal_splits_ = 0;
    std::size_t gets_found_ = 0;
    std::size_t range_keys_ = 0;

    PageAccessLogger logger_;

    std::size_t TraverseToLeaf(int key, std::vector<std::size_t>* path = nullptr);
    void RecordPageAccess(PageId page_id, AccessType type);
};

} // namespace pageforge
