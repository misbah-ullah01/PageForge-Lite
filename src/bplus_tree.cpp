#include "bplus_tree.h"

#include <algorithm>
#include <sstream>

namespace pageforge {

BPlusTree::BPlusTree() {
    Node root;
    root.page_id = 1;
    root.is_leaf = true;
    nodes_.push_back(std::move(root));
    root_idx_ = 0;
    next_page_id_ = 2;
    height_ = 1;
}

void BPlusTree::RecordPageAccess(PageId page_id, AccessType type) {
    logger_.Record(page_id, type);
}

std::size_t BPlusTree::TraverseToLeaf(int key, std::vector<std::size_t>* path) {
    std::size_t cur = root_idx_;
    while (!nodes_[cur].is_leaf) {
        RecordPageAccess(nodes_[cur].page_id, AccessType::Read);
        if (path != nullptr) {
            path->push_back(cur);
        }
        const auto& keys = nodes_[cur].keys;
        const std::size_t child_pos = static_cast<std::size_t>(
            std::upper_bound(keys.begin(), keys.end(), key) - keys.begin());
        cur = nodes_[cur].children[child_pos];
    }
    if (path != nullptr) {
        path->push_back(cur);
    }
    return cur;
}

bool BPlusTree::Get(int key) {
    const std::size_t leaf_idx = TraverseToLeaf(key);
    const Node& leaf = nodes_[leaf_idx];
    RecordPageAccess(leaf.page_id, AccessType::Read);

    const bool found = std::binary_search(leaf.keys.begin(), leaf.keys.end(), key);
    if (found) {
        ++gets_found_;
    }
    return found;
}

void BPlusTree::Insert(int key) {
    std::vector<std::size_t> path;
    const std::size_t leaf_idx = TraverseToLeaf(key, &path);
    Node& leaf = nodes_[leaf_idx];
    RecordPageAccess(leaf.page_id, AccessType::Write);

    auto it = std::lower_bound(leaf.keys.begin(), leaf.keys.end(), key);
    if (it != leaf.keys.end() && *it == key) {
        return;
    }
    leaf.keys.insert(it, key);

    // Leaf and internal splits will be added in Phases 3.1 and 3.2.
}

bool BPlusTree::Delete(int /*key*/) {
    // Implemented in Phase 3.3.
    return false;
}

std::size_t BPlusTree::RangeScan(int /*lo*/, int /*hi*/) {
    // Implemented in Phase 3.3.
    return 0;
}

BPlusTree::Stats BPlusTree::GetStats() const {
    Stats s;
    s.height = height_;
    s.nodes = nodes_.size();
    s.leaf_splits = leaf_splits_;
    s.internal_splits = internal_splits_;
    s.gets_found = gets_found_;
    s.range_keys = range_keys_;
    s.total_accesses = logger_.Count();
    return s;
}

std::string BPlusTree::StructureLine() const {
    const Stats s = GetStats();
    std::ostringstream oss;
    oss << "btree," << s.height << "," << s.nodes << "," << s.leaf_splits << ","
        << s.internal_splits << "," << s.gets_found << "," << s.range_keys << ","
        << s.total_accesses;
    return oss.str();
}

} // namespace pageforge
