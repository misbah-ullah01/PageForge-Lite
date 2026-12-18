#pragma once

#include <cstddef>

namespace pageforge {

using PageId = int;

/**
 * Abstract base class for all buffer pool page-replacement policies.
 *
 * Every concrete policy (LRU, Clock, LRU-2, ARC) implements this interface
 * so BufferPool can swap policies without changing its simulation loop.
 */
class Policy {
public:
    virtual ~Policy() = default;

    /**
     * Called on every access to a resident page, and immediately after a
     * page is loaded into the buffer pool on a miss.
     */
    virtual void RecordAccess(PageId page) = 0;

    /**
     * Optional hook called by BufferPool on a cache miss, before Evict() is
     * invoked (if the pool is full). Policies with ghost lists (such as ARC)
     * can override this to update adaptive parameters before victim selection.
     */
    virtual void OnMiss(PageId /*page*/) {}

    /**
     * Selects and returns the victim PageId to evict when the pool is full.
     */
    virtual PageId Evict() = 0;

    /**
     * Removes a previously evicted page from the policy's resident tracking.
     */
    virtual void Remove(PageId page) = 0;

    /**
     * Returns the number of pages currently tracked as resident by the policy.
     */
    virtual std::size_t Size() const = 0;
};

} // namespace pageforge
