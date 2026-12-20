#include "buffer_pool.h"

#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <utility>

namespace pageforge {

BufferPool::BufferPool(std::size_t num_frames, std::unique_ptr<Policy> policy)
    : capacity_(num_frames), policy_(std::move(policy)) {
    if (capacity_ == 0) {
        throw std::invalid_argument("BufferPool: num_frames must be greater than 0");
    }
    if (!policy_) {
        throw std::invalid_argument("BufferPool: policy must not be null");
    }
}

bool BufferPool::Access(PageId page, AccessType type) {
    if (resident_.count(page) > 0) {
        ++stats_.hits;
        if (type == AccessType::Write) {
            dirty_.insert(page);
        }
        policy_->RecordAccess(page);
        return true;
    }

    ++stats_.misses;
    policy_->OnMiss(page);

    if (resident_.size() == capacity_) {
        const PageId victim = policy_->Evict();
        policy_->Remove(victim);
        resident_.erase(victim);
        ++stats_.evictions;

        if (dirty_.erase(victim) > 0) {
            ++stats_.writebacks;
        }
    }

    resident_.insert(page);
    if (type == AccessType::Write) {
        dirty_.insert(page);
    }
    policy_->RecordAccess(page);
    return false;
}

bool BufferPool::Access(PageId page, char op) {
    if (op == 'R') {
        return Access(page, AccessType::Read);
    }
    if (op == 'W') {
        return Access(page, AccessType::Write);
    }
    throw std::invalid_argument(
        std::string("BufferPool: invalid access op '") + op + "' (expected R or W)"
    );
}

void BufferPool::RunTrace(const std::vector<TraceEntry>& trace) {
    for (const auto& entry : trace) {
        Access(entry.page_id, entry.type);
    }
}

std::string BufferPool::FormatSummary(const std::string& policy_name) const {
    std::ostringstream oss;
    oss << policy_name << ","
        << capacity_ << ","
        << stats_.hits << ","
        << stats_.misses << ","
        << stats_.evictions << ","
        << stats_.writebacks << ","
        << std::fixed << std::setprecision(4) << stats_.HitRatio();
    return oss.str();
}

} // namespace pageforge
