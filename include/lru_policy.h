#pragma once

#include <cstddef>
#include <list>
#include <unordered_map>

#include "policy.h"

namespace pageforge {

/**
 * Least Recently Used (LRU) page-replacement policy.
 *
 * Uses a doubly linked list (front = MRU, back = LRU) paired with an
 * unordered_map from PageId to list iterator for O(1) RecordAccess, Evict,
 * Remove, and Size operations.
 */
class LRUPolicy : public Policy {
public:
    LRUPolicy() = default;

    void RecordAccess(PageId page) override;
    PageId Evict() override;
    void Remove(PageId page) override;
    std::size_t Size() const override;

private:
    std::list<PageId> order_;
    std::unordered_map<PageId, std::list<PageId>::iterator> pos_;
};

} // namespace pageforge
