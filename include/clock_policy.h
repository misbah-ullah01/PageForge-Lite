#pragma once

#include "policy.h"

#include <cstddef>
#include <unordered_map>
#include <vector>

namespace pageforge {

/**
 * Clock (Second-Chance) page-replacement policy.
 *
 * Maintains a fixed ring of N frames, each with a reference bit, and a clock
 * hand starting at frame 0. Free frames are filled in order 0, 1, 2, ...
 * On eviction, the hand sweeps forward: frames with bit 1 are cleared to 0,
 * and the first frame with bit 0 is chosen as the victim.
 */
class ClockPolicy : public Policy {
public:
    explicit ClockPolicy(std::size_t capacity);

    void RecordAccess(PageId page) override;
    PageId Evict() override;
    void Remove(PageId page) override;
    std::size_t Size() const override;

private:
    struct Frame {
        bool occupied = false;
        PageId page = -1;
        bool ref_bit = false;
    };

    std::size_t capacity_;
    std::size_t hand_ = 0;
    std::size_t size_ = 0;
    std::vector<Frame> frames_;
    std::unordered_map<PageId, std::size_t> page_to_frame_;
};

} // namespace pageforge
