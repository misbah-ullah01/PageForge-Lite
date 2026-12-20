#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <unordered_set>
#include <vector>

#include "policy.h"
#include "trace_reader.h"

namespace pageforge {

struct BufferPoolStats {
    std::uint64_t hits = 0;
    std::uint64_t misses = 0;
    std::uint64_t evictions = 0;
    std::uint64_t writebacks = 0;

    double HitRatio() const {
        const std::uint64_t total = hits + misses;
        if (total == 0) {
            return 0.0;
        }
        return static_cast<double>(hits) / static_cast<double>(total);
    }
};

/**
 * Simulates a fixed-size database buffer pool using a pluggable Policy.
 *
 * Rules:
 *  - A hit occurs when the requested page is already resident.
 *  - On a miss when full, OnMiss(page) is called, then Evict() picks a victim,
 *    Remove(victim) clears it from the policy, and if dirty, writebacks++ is recorded.
 *  - A Write ('W') marks the page dirty on either a hit or a load after a miss.
 *  - Pages remaining in the pool at the end of a trace are not flushed.
 */
class BufferPool {
public:
    BufferPool(std::size_t num_frames, std::unique_ptr<Policy> policy);

    // Simulates a single page access. Returns true on hit, false on miss.
    bool Access(PageId page, AccessType type);

    // Convenience overload accepting 'R' or 'W'.
    bool Access(PageId page, char op);

    // Runs an entire trace sequence through the buffer pool.
    void RunTrace(const std::vector<TraceEntry>& trace);

    const BufferPoolStats& Stats() const { return stats_; }
    std::size_t Capacity() const { return capacity_; }
    std::size_t ResidentCount() const { return resident_.size(); }
    bool IsResident(PageId page) const { return resident_.count(page) > 0; }
    bool IsDirty(PageId page) const { return dirty_.count(page) > 0; }

    // Formats: <policy>,<frames>,<hits>,<misses>,<evictions>,<writebacks>,<hit_ratio>
    std::string FormatSummary(const std::string& policy_name) const;

private:
    std::size_t capacity_;
    std::unique_ptr<Policy> policy_;
    std::unordered_set<PageId> resident_;
    std::unordered_set<PageId> dirty_;
    BufferPoolStats stats_;
};

} // namespace pageforge
