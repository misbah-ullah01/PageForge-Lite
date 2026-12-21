#pragma once

#include "trace_reader.h"

#include <cstddef>
#include <map>
#include <string>
#include <vector>

namespace pageforge {

class BPlusTree {
public:
    static constexpr std::size_t kMaxKeys = 4;

    struct Stats {
        std::size_t height = 1;
        std::size_t num_nodes = 1;
        std::size_t leaf_splits = 0;
        std::size_t internal_splits = 0;
        std::size_t gets_found = 0;
        std::size_t range_keys = 0;
        std::size_t total_accesses = 0;
    };

    BPlusTree();

    bool Get(int key);
    void Insert(int key);
    bool Delete(int key);
    std::size_t Range(int low, int high);

    const std::vector<TraceEntry>& AccessLog() const { return access_log_; }
    void ClearAccessLog() { access_log_.clear(); }
    Stats GetStats() const;
    std::string StructureLine() const;

private:
    struct Node {
        PageId page_id;
        bool leaf;
        std::vector<int> keys;
        std::vector<PageId> children;
        PageId next_leaf = -1;
    };

    PageId root_id_;
    PageId next_page_id_;
    std::map<PageId, Node> nodes_;
    std::vector<TraceEntry> access_log_;
    std::size_t leaf_splits_ = 0;
    std::size_t internal_splits_ = 0;
    std::size_t gets_found_ = 0;
    std::size_t range_keys_ = 0;

    void Record(PageId page_id, AccessType type);
    PageId FindLeaf(int key);
    PageId ChooseChild(const Node& node, int key) const;
    Node& FindNode(PageId page_id);
    PageId CreateLeaf();
    PageId CreateInternal();
    void FindLeafWithPath(int key, std::vector<PageId>& path);
    void InsertSeparator(std::vector<PageId>& path, PageId left_id,
                         int separator, PageId right_id);
};

} // namespace pageforge
