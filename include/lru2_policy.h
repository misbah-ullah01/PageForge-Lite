#pragma once

#include <cstddef>
#include <cstdint>
#include <unordered_map>

#include "policy.h"

namespace pageforge {

/**
 * LRU-2 (LRU-K with K=2) page-replacement policy.
 *
 * Tracks the last two access timestamps (0-based logical clock incremented on
 * every RecordAccess call) for each resident page:
 *  - Pages with fewer than 2 accesses are evicted first, choosing the one with
 *    the earliest first access time.
 *  - Otherwise, evicts the page whose second-most-recent access time is oldest.
 *  - History for a page is completely deleted when Remove(page) is called.
 */
class LRU2Policy : public Policy {
public:
    LRU2Policy() = default;

    void RecordAccess(PageId page) override;
    PageId Evict() override;
    void Remove(PageId page) override;
    std::size_t Size() const override;

private:
    struct AccessHistory {
        std::uint64_t oldest = 0;  // 1st access (if count==1) or 2nd-most-recent (if count==2)
        std::uint64_t recent = 0;  // most recent access (valid when count==2)
        std::uint8_t count = 0;    // 1 or 2
    };

    std::uint64_t logical_time_ = 0;
    std::unordered_map<PageId, AccessHistory> history_;
};

} // namespace pageforge
