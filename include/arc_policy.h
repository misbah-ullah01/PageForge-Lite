#pragma once

#include "policy.h"

#include <cstddef>
#include <list>
#include <unordered_map>

namespace pageforge {

/**
 * Adaptive Replacement Cache (ARC) page-replacement policy.
 *
 * Implements Megiddo & Modha's ARC algorithm with resident lists T1 (recency)
 * and T2 (frequency), ghost lists B1 and B2, and adaptive target parameter p.
 */
class ARCPolicy : public Policy {
public:
    explicit ARCPolicy(std::size_t capacity);

    void RecordAccess(PageId page) override;
    void OnMiss(PageId page) override;
    PageId Evict() override;
    void Remove(PageId page) override;
    std::size_t Size() const override;

    double TargetP() const { return p_; }

private:
    std::size_t capacity_;
    double p_;

    std::list<PageId> t1_;
    std::list<PageId> t2_;
    std::list<PageId> b1_;
    std::list<PageId> b2_;

    std::unordered_map<PageId, std::list<PageId>::iterator> t1_map_;
    std::unordered_map<PageId, std::list<PageId>::iterator> t2_map_;
    std::unordered_map<PageId, std::list<PageId>::iterator> b1_map_;
    std::unordered_map<PageId, std::list<PageId>::iterator> b2_map_;

    bool last_miss_in_b2_ = false;
    bool drop_t1_without_ghost_ = false;

    void MoveToT2MRU(PageId page);
    void EvictFromT1(bool add_to_b1);
    void EvictFromT2();
};

} // namespace pageforge
