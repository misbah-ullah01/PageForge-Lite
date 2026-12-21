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
    RecordPageAccess(nodes_[leaf_idx].page_id, AccessType::Write);

    {
        auto& keys = nodes_[leaf_idx].keys;
        auto it = std::lower_bound(keys.begin(), keys.end(), key);
        if (it != keys.end() && *it == key) {
            return;
        }
        keys.insert(it, key);
        if (keys.size() <= kMaxKeys) {
            return;
        }
    }

    // Leaf overflow (5 keys): left keeps 3, new right leaf takes last 2.
    ++leaf_splits_;
    Node right_leaf;
    right_leaf.page_id = next_page_id_++;
    right_leaf.is_leaf = true;
    right_leaf.keys.assign(nodes_[leaf_idx].keys.begin() + 3, nodes_[leaf_idx].keys.end());
    nodes_[leaf_idx].keys.resize(3);
    right_leaf.next_leaf = nodes_[leaf_idx].next_leaf;

    const std::size_t right_leaf_idx = nodes_.size();
    nodes_.push_back(std::move(right_leaf));
    nodes_[leaf_idx].next_leaf = right_leaf_idx;
    RecordPageAccess(nodes_[right_leaf_idx].page_id, AccessType::Write);

    int separator = nodes_[right_leaf_idx].keys[0];
    std::size_t left_child_idx = leaf_idx;
    std::size_t right_child_idx = right_leaf_idx;

    // Walk back up path (path.back() is leaf_idx).
    std::size_t parent_depth = path.size() - 1;
    while (true) {
        if (parent_depth == 0) {
            // Root split: create a new root with one separator key.
            Node new_root;
            new_root.page_id = next_page_id_++;
            new_root.is_leaf = false;
            new_root.keys = {separator};
            new_root.children = {left_child_idx, right_child_idx};

            const std::size_t new_root_idx = nodes_.size();
            nodes_.push_back(std::move(new_root));
            root_idx_ = new_root_idx;
            ++height_;
            RecordPageAccess(nodes_[new_root_idx].page_id, AccessType::Write);
            break;
        }

        const std::size_t parent_idx = path[parent_depth - 1];
        RecordPageAccess(nodes_[parent_idx].page_id, AccessType::Write);

        auto& p_children = nodes_[parent_idx].children;
        auto& p_keys = nodes_[parent_idx].keys;
        auto child_it = std::find(p_children.begin(), p_children.end(), left_child_idx);
        const std::size_t pos = static_cast<std::size_t>(child_it - p_children.begin());

        p_keys.insert(p_keys.begin() + static_cast<std::ptrdiff_t>(pos), separator);
        p_children.insert(p_children.begin() + static_cast<std::ptrdiff_t>(pos + 1),
                          right_child_idx);

        if (p_keys.size() <= kMaxKeys) {
            break;
        }

        // Internal overflow (5 keys): left keeps 2, middle moves up, right takes 2.
        ++internal_splits_;
        const int up_key = nodes_[parent_idx].keys[2];

        Node right_node;
        right_node.page_id = next_page_id_++;
        right_node.is_leaf = false;
        right_node.keys.assign(nodes_[parent_idx].keys.begin() + 3,
                               nodes_[parent_idx].keys.end());
        right_node.children.assign(nodes_[parent_idx].children.begin() + 3,
                                   nodes_[parent_idx].children.end());
        nodes_[parent_idx].keys.resize(2);
        nodes_[parent_idx].children.resize(3);

        const std::size_t right_node_idx = nodes_.size();
        nodes_.push_back(std::move(right_node));
        RecordPageAccess(nodes_[right_node_idx].page_id, AccessType::Write);

        separator = up_key;
        left_child_idx = parent_idx;
        right_child_idx = right_node_idx;
        --parent_depth;
    }
}

bool BPlusTree::Delete(int key) {
    const std::size_t leaf_idx = TraverseToLeaf(key);
    Node& leaf = nodes_[leaf_idx];

    auto it = std::lower_bound(leaf.keys.begin(), leaf.keys.end(), key);
    if (it != leaf.keys.end() && *it == key) {
        RecordPageAccess(leaf.page_id, AccessType::Write);
        leaf.keys.erase(it);
        return true;
    }

    RecordPageAccess(leaf.page_id, AccessType::Read);
    return false;
}

std::size_t BPlusTree::RangeScan(int lo, int hi) {
    std::size_t cur = TraverseToLeaf(lo);
    std::size_t count = 0;

    while (cur != kInvalidIndex) {
        const Node& leaf = nodes_[cur];
        RecordPageAccess(leaf.page_id, AccessType::Read);

        bool hit_above_hi = false;
        for (int k : leaf.keys) {
            if (k > hi) {
                hit_above_hi = true;
                break;
            }
            if (k >= lo) {
                ++count;
            }
        }

        if (hit_above_hi) {
            break;
        }
        cur = leaf.next_leaf;
    }

    range_keys_ += count;
    return count;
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
