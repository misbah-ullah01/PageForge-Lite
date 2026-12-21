#include "bplus_tree.h"

#include <string>

namespace pageforge {

BPlusTree::BPlusTree()
    : root_id_(1), next_page_id_(2) {
    nodes_[root_id_] = Node{root_id_, true, {}, {}, -1};
}

void BPlusTree::Record(PageId page_id, AccessType type) {
    access_log_.push_back(TraceEntry{page_id, type});
}

BPlusTree::Node& BPlusTree::FindNode(PageId page_id) {
    return nodes_.at(page_id);
}

PageId BPlusTree::ChooseChild(const BPlusTree::Node& node, int key) const {
    std::size_t i = 0;
    while (i < node.keys.size() && key > node.keys[i]) {
        ++i;
    }
    return node.children[i];
}

void BPlusTree::FindLeafWithPath(int key, std::vector<PageId>& path) {
    PageId current = root_id_;
    while (true) {
        Node& node = FindNode(current);
        if (node.leaf) {
            return;
        }
        path.push_back(current);
        Record(current, AccessType::Read);
        current = ChooseChild(node, key);
    }
}

PageId BPlusTree::FindLeaf(int key) {
    std::vector<PageId> path;
    FindLeafWithPath(key, path);
    PageId current = root_id_;
    while (!FindNode(current).leaf) {
        current = ChooseChild(FindNode(current), key);
    }
    return current;
}

PageId BPlusTree::CreateLeaf() {
    PageId id = next_page_id_++;
    nodes_[id] = Node{id, true, {}, {}, -1};
    return id;
}

PageId BPlusTree::CreateInternal() {
    PageId id = next_page_id_++;
    nodes_[id] = Node{id, false, {}, {}, -1};
    return id;
}

bool BPlusTree::Get(int key) {
    PageId leaf_id = root_id_;
    while (true) {
        Node& node = FindNode(leaf_id);
        if (node.leaf) {
            break;
        }
        Record(leaf_id, AccessType::Read);
        leaf_id = ChooseChild(node, key);
    }
    Record(leaf_id, AccessType::Read);
    Node& leaf = FindNode(leaf_id);
    bool found = false;
    for (int stored : leaf.keys) {
        if (stored == key) {
            found = true;
            break;
        }
    }
    if (found) {
        ++gets_found_;
    }
    return found;
}

void BPlusTree::Insert(int key) {
    std::vector<PageId> path;
    PageId leaf_id = root_id_;
    while (true) {
        Node& node = FindNode(leaf_id);
        if (node.leaf) {
            break;
        }
        path.push_back(leaf_id);
        Record(leaf_id, AccessType::Read);
        leaf_id = ChooseChild(node, key);
    }

    Node& leaf = FindNode(leaf_id);
    std::size_t insert_index = 0;
    while (insert_index < leaf.keys.size() &&
           leaf.keys[insert_index] < key) {
        ++insert_index;
    }
    if (insert_index < leaf.keys.size() && leaf.keys[insert_index] == key) {
        Record(leaf_id, AccessType::Write);
        return;
    }

    leaf.keys.insert(leaf.keys.begin() + insert_index, key);
    Record(leaf_id, AccessType::Write);

    if (leaf.keys.size() <= kMaxKeys) {
        return;
    }

    PageId right_id = CreateLeaf();
    Node& right = FindNode(right_id);
    right.keys.assign(leaf.keys.begin() + 3, leaf.keys.end());
    leaf.keys.resize(3);
    right.next_leaf = leaf.next_leaf;
    leaf.next_leaf = right_id;
    Record(right_id, AccessType::Write);
    ++leaf_splits_;

    InsertSeparator(path, leaf_id, right.keys.front(), right_id);
}

void BPlusTree::InsertSeparator(std::vector<PageId>& path, PageId left_id,
                                int separator, PageId right_id) {
    if (path.empty()) {
        PageId new_root_id = CreateInternal();
        Node& new_root = FindNode(new_root_id);
        new_root.keys.push_back(separator);
        new_root.children = {left_id, right_id};
        root_id_ = new_root_id;
        Record(new_root_id, AccessType::Write);
        internal_splits_ = 1;
        return;
    }

    PageId parent_id = path.back();
    path.pop_back();
    Node& parent = FindNode(parent_id);
    Record(parent_id, AccessType::Write);

    std::size_t index = 0;
    while (index < parent.children.size() && parent.children[index] != left_id) {
        ++index;
    }
    parent.keys.insert(parent.keys.begin() + index, separator);
    parent.children.insert(parent.children.begin() + index + 1, right_id);

    if (parent.keys.size() <= kMaxKeys) {
        return;
    }

    PageId new_right_id = CreateInternal();
    Node& new_right = FindNode(new_right_id);
    int middle = parent.keys[2];

    new_right.keys.assign(parent.keys.begin() + 3, parent.keys.end());
    new_right.children.assign(parent.children.begin() + 3, parent.children.end());
    parent.keys.resize(2);
    parent.children.resize(3);

    Record(new_right_id, AccessType::Write);
    InsertSeparator(path, parent_id, middle, new_right_id);
}

bool BPlusTree::Delete(int key) {
    std::vector<PageId> path;
    PageId leaf_id = root_id_;
    while (true) {
        Node& node = FindNode(leaf_id);
        if (node.leaf) {
            break;
        }
        path.push_back(leaf_id);
        Record(leaf_id, AccessType::Read);
        leaf_id = ChooseChild(node, key);
    }

    Node& leaf = FindNode(leaf_id);
    std::size_t delete_index = 0;
    while (delete_index < leaf.keys.size() && leaf.keys[delete_index] != key) {
        ++delete_index;
    }
    if (delete_index < leaf.keys.size()) {
        Record(leaf_id, AccessType::Write);
        leaf.keys.erase(leaf.keys.begin() + delete_index);
        return true;
    }
    Record(leaf_id, AccessType::Read);
    return false;
}

std::size_t BPlusTree::Range(int low, int high) {
    std::vector<PageId> path;
    PageId leaf_id = root_id_;
    while (true) {
        Node& node = FindNode(leaf_id);
        if (node.leaf) {
            break;
        }
        path.push_back(leaf_id);
        Record(leaf_id, AccessType::Read);
        leaf_id = ChooseChild(node, low);
    }

    std::size_t count = 0;
    while (leaf_id != -1) {
        Node& leaf = FindNode(leaf_id);
        Record(leaf_id, AccessType::Read);
        bool all_at_most_high = true;
        for (int key : leaf.keys) {
            if (key > high) {
                all_at_most_high = false;
                break;
            }
            if (key >= low) {
                ++count;
            }
        }
        if (!all_at_most_high || leaf.next_leaf == -1) {
            break;
        }
        leaf_id = leaf.next_leaf;
    }
    range_keys_ = count;
    return count;
}

BPlusTree::Stats BPlusTree::GetStats() const {
    std::size_t height = 1;
    PageId current = root_id_;
    while (!nodes_.at(current).leaf) {
        ++height;
        current = nodes_.at(current).children.front();
    }
    return Stats{
        height,
        nodes_.size(),
        leaf_splits_,
        internal_splits_,
        gets_found_,
        range_keys_,
        access_log_.size(),
    };
}

std::string BPlusTree::StructureLine() const {
    Stats s = GetStats();
    return "btree," + std::to_string(s.height) + "," +
           std::to_string(s.num_nodes) + "," +
           std::to_string(s.leaf_splits) + "," +
           std::to_string(s.internal_splits) + "," +
           std::to_string(s.gets_found) + "," +
           std::to_string(s.range_keys) + "," +
           std::to_string(s.total_accesses);
}

} // namespace pageforge
