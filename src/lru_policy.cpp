#include "lru_policy.h"

#include <stdexcept>

namespace pageforge {

void LRUPolicy::RecordAccess(PageId page) {
    auto it = pos_.find(page);
    if (it != pos_.end()) {
        order_.splice(order_.begin(), order_, it->second);
        return;
    }

    order_.push_front(page);
    pos_[page] = order_.begin();
}

PageId LRUPolicy::Evict() {
    if (order_.empty()) {
        throw std::runtime_error("LRUPolicy::Evict called on empty policy");
    }
    return order_.back();
}

void LRUPolicy::Remove(PageId page) {
    auto it = pos_.find(page);
    if (it != pos_.end()) {
        order_.erase(it->second);
        pos_.erase(it);
    }
}

std::size_t LRUPolicy::Size() const {
    return order_.size();
}

} // namespace pageforge
