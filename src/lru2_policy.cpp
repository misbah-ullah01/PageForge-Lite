#include "lru2_policy.h"

#include <stdexcept>

namespace pageforge {

void LRU2Policy::RecordAccess(PageId page) {
    const std::uint64_t now = logical_time_++;
    auto it = history_.find(page);
    if (it == history_.end()) {
        history_.emplace(page, AccessHistory{now, now, 1});
        return;
    }

    AccessHistory& entry = it->second;
    if (entry.count == 1) {
        entry.recent = now;
        entry.count = 2;
    } else {
        entry.oldest = entry.recent;
        entry.recent = now;
    }
}

PageId LRU2Policy::Evict() {
    if (history_.empty()) {
        throw std::runtime_error("LRU2Policy::Evict called on empty policy");
    }

    bool has_candidate = false;
    bool found_inf = false;
    PageId victim = 0;
    std::uint64_t best_time = 0;

    for (const auto& kv : history_) {
        const PageId page = kv.first;
        const AccessHistory& entry = kv.second;
        const bool is_inf = (entry.count < 2);

        if (is_inf) {
            // Pages with < 2 accesses always take priority; tie-break by earliest 1st access.
            if (!found_inf || entry.oldest < best_time) {
                has_candidate = true;
                found_inf = true;
                victim = page;
                best_time = entry.oldest;
            }
        } else if (!found_inf) {
            // All candidates so far have >= 2 accesses; choose oldest 2nd-most-recent access.
            if (!has_candidate || entry.oldest < best_time) {
                has_candidate = true;
                victim = page;
                best_time = entry.oldest;
            }
        }
    }

    return victim;
}

void LRU2Policy::Remove(PageId page) {
    history_.erase(page);
}

std::size_t LRU2Policy::Size() const {
    return history_.size();
}

} // namespace pageforge
