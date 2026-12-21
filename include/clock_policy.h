#pragma once

#include <cstddef>
#include <vector>

#include "policy.h"

namespace pageforge {

class ClockPolicy : public Policy {
public:
    explicit ClockPolicy(std::size_t capacity);

    void RecordAccess(PageId page) override;
    PageId Evict() override;
    void Remove(PageId page) override;
    std::size_t Size() const override;

private:
    std::size_t capacity_;
    std::size_t hand_ = 0;
    std::vector<PageId> pages_;
    std::vector<bool> ref_bits_;
    std::vector<bool> occupied_;
    std::size_t next_free_ = 0;
    std::size_t evict_slot_ = 0;
    bool has_evicted_slot_ = false;
};

} // namespace pageforge
