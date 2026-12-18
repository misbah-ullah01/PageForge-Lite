#include "clock_policy.h"

#include <stdexcept>

namespace pageforge {

ClockPolicy::ClockPolicy(std::size_t capacity)
    : capacity_(capacity), frames_(capacity) {}

void ClockPolicy::RecordAccess(PageId page) {
    auto it = page_to_frame_.find(page);
    if (it != page_to_frame_.end()) {
        frames_[it->second].ref_bit = true;
        return;
    }

    if (capacity_ == 0 || size_ >= capacity_) {
        throw std::runtime_error("ClockPolicy::RecordAccess: no free frame available");
    }

    // Fill free frames in order 0, 1, 2, ... (or reuse the frame freed by Remove).
    for (std::size_t idx = 0; idx < capacity_; ++idx) {
        if (!frames_[idx].occupied) {
            frames_[idx].occupied = true;
            frames_[idx].page = page;
            frames_[idx].ref_bit = true;
            page_to_frame_[page] = idx;
            ++size_;
            return;
        }
    }
}

PageId ClockPolicy::Evict() {
    if (capacity_ == 0 || size_ == 0) {
        throw std::runtime_error("ClockPolicy::Evict: policy is empty");
    }

    // Sweep at most 2 * capacity_ steps (guaranteed to find a 0 bit in <= capacity_ + 1
    // steps when all frames are occupied).
    std::size_t scanned = 0;
    while (scanned < 2 * capacity_) {
        Frame& frame = frames_[hand_];
        if (!frame.occupied) {
            hand_ = (hand_ + 1) % capacity_;
            ++scanned;
            continue;
        }

        if (frame.ref_bit) {
            frame.ref_bit = false;
            hand_ = (hand_ + 1) % capacity_;
            ++scanned;
        } else {
            PageId victim = frame.page;
            hand_ = (hand_ + 1) % capacity_;
            return victim;
        }
    }

    throw std::runtime_error("ClockPolicy::Evict: failed to locate victim");
}

void ClockPolicy::Remove(PageId page) {
    auto it = page_to_frame_.find(page);
    if (it == page_to_frame_.end()) {
        return;
    }

    std::size_t idx = it->second;
    frames_[idx].occupied = false;
    frames_[idx].page = -1;
    frames_[idx].ref_bit = false;
    page_to_frame_.erase(it);
    --size_;
}

std::size_t ClockPolicy::Size() const {
    return size_;
}

} // namespace pageforge
