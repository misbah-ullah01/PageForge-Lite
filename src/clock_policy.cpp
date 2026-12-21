#include "clock_policy.h"

#include <stdexcept>

namespace pageforge {

ClockPolicy::ClockPolicy(std::size_t capacity)
    : capacity_(capacity), pages_(capacity, 0), ref_bits_(capacity, false),
      occupied_(capacity, false) {
    if (capacity_ == 0) {
        throw std::invalid_argument("ClockPolicy capacity must be greater than 0");
    }
}

void ClockPolicy::RecordAccess(PageId page) {
    for (std::size_t i = 0; i < capacity_; ++i) {
        if (occupied_[i] && pages_[i] == page) {
            ref_bits_[i] = true;
            return;
        }
    }

    if (has_evicted_slot_) {
        const std::size_t slot = evict_slot_;
        pages_[slot] = page;
        ref_bits_[slot] = true;
        occupied_[slot] = true;
        has_evicted_slot_ = false;
        return;
    }

    if (next_free_ < capacity_) {
        const std::size_t slot = next_free_++;
        pages_[slot] = page;
        ref_bits_[slot] = true;
        occupied_[slot] = true;
        return;
    }
    throw std::runtime_error("ClockPolicy: no free frame for new page");
}

PageId ClockPolicy::Evict() {
    while (true) {
        if (ref_bits_[hand_]) {
            ref_bits_[hand_] = false;
            hand_ = (hand_ + 1) % capacity_;
        } else {
            evict_slot_ = hand_;
            has_evicted_slot_ = true;
            PageId victim = pages_[hand_];
            hand_ = (hand_ + 1) % capacity_;
            return victim;
        }
    }
}

void ClockPolicy::Remove(PageId page) {
    for (std::size_t i = 0; i < capacity_; ++i) {
        if (pages_[i] == page) {
            pages_[i] = 0;
            ref_bits_[i] = false;
            occupied_[i] = false;
            return;
        }
    }
}

std::size_t ClockPolicy::Size() const {
    std::size_t size = 0;
    for (bool present : occupied_) {
        if (present) {
            ++size;
        }
    }
    return size;
}

} // namespace pageforge
