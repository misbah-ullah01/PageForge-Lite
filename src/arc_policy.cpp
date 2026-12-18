#include "arc_policy.h"

#include <algorithm>
#include <stdexcept>

namespace pageforge {

ARCPolicy::ARCPolicy(std::size_t capacity)
    : capacity_(capacity), p_(0.0) {
    if (capacity_ == 0) {
        throw std::invalid_argument("ARCPolicy capacity must be greater than 0");
    }
}

void ARCPolicy::OnMiss(PageId page) {
    last_miss_in_b2_ = false;
    drop_t1_without_ghost_ = false;

    if (b1_map_.count(page)) {
        double delta = (b1_.size() >= b2_.size())
                           ? 1.0
                           : static_cast<double>(b2_.size()) / static_cast<double>(b1_.size());
        p_ = std::min(static_cast<double>(capacity_), p_ + delta);
        return;
    }

    if (b2_map_.count(page)) {
        double delta = (b2_.size() >= b1_.size())
                           ? 1.0
                           : static_cast<double>(b1_.size()) / static_cast<double>(b2_.size());
        p_ = std::max(0.0, p_ - delta);
        last_miss_in_b2_ = true;
        return;
    }

    // Case IV: page is not in T1, T2, B1, or B2.
    std::size_t l1_size = t1_.size() + b1_.size();
    if (l1_size == capacity_) {
        if (t1_.size() < capacity_) {
            if (!b1_.empty()) {
                PageId ghost = b1_.back();
                b1_.pop_back();
                b1_map_.erase(ghost);
            }
        } else {
            drop_t1_without_ghost_ = true;
        }
    } else if (l1_size < capacity_) {
        std::size_t total = t1_.size() + t2_.size() + b1_.size() + b2_.size();
        if (total >= capacity_ && total == 2 * capacity_) {
            if (!b2_.empty()) {
                PageId ghost = b2_.back();
                b2_.pop_back();
                b2_map_.erase(ghost);
            }
        }
    }
}

PageId ARCPolicy::Evict() {
    if (t1_.empty() && t2_.empty()) {
        throw std::runtime_error("ARCPolicy::Evict called on empty policy");
    }

    if (drop_t1_without_ghost_ && !t1_.empty()) {
        PageId victim = t1_.back();
        EvictFromT1(false);
        drop_t1_without_ghost_ = false;
        return victim;
    }

    bool evict_t1 = !t1_.empty() &&
                    (static_cast<double>(t1_.size()) > p_ ||
                     (last_miss_in_b2_ && static_cast<double>(t1_.size()) == p_));

    if (evict_t1) {
        PageId victim = t1_.back();
        EvictFromT1(true);
        return victim;
    }

    if (!t2_.empty()) {
        PageId victim = t2_.back();
        EvictFromT2();
        return victim;
    }

    PageId victim = t1_.back();
    EvictFromT1(true);
    return victim;
}

void ARCPolicy::EvictFromT1(bool add_to_b1) {
    PageId victim = t1_.back();
    t1_.pop_back();
    t1_map_.erase(victim);
    if (add_to_b1) {
        b1_.push_front(victim);
        b1_map_[victim] = b1_.begin();
    }
}

void ARCPolicy::EvictFromT2() {
    PageId victim = t2_.back();
    t2_.pop_back();
    t2_map_.erase(victim);
    b2_.push_front(victim);
    b2_map_[victim] = b2_.begin();
}

void ARCPolicy::Remove(PageId page) {
    auto it1 = t1_map_.find(page);
    if (it1 != t1_map_.end()) {
        t1_.erase(it1->second);
        t1_map_.erase(it1);
        return;
    }
    auto it2 = t2_map_.find(page);
    if (it2 != t2_map_.end()) {
        t2_.erase(it2->second);
        t2_map_.erase(it2);
    }
}

void ARCPolicy::RecordAccess(PageId page) {
    auto it1 = t1_map_.find(page);
    if (it1 != t1_map_.end()) {
        t1_.erase(it1->second);
        t1_map_.erase(it1);
        MoveToT2MRU(page);
        return;
    }

    auto it2 = t2_map_.find(page);
    if (it2 != t2_map_.end()) {
        t2_.splice(t2_.begin(), t2_, it2->second);
        return;
    }

    auto ib1 = b1_map_.find(page);
    if (ib1 != b1_map_.end()) {
        b1_.erase(ib1->second);
        b1_map_.erase(ib1);
        MoveToT2MRU(page);
        return;
    }

    auto ib2 = b2_map_.find(page);
    if (ib2 != b2_map_.end()) {
        b2_.erase(ib2->second);
        b2_map_.erase(ib2);
        MoveToT2MRU(page);
        return;
    }

    t1_.push_front(page);
    t1_map_[page] = t1_.begin();
}

void ARCPolicy::MoveToT2MRU(PageId page) {
    t2_.push_front(page);
    t2_map_[page] = t2_.begin();
}

std::size_t ARCPolicy::Size() const {
    return t1_.size() + t2_.size();
}

} // namespace pageforge
