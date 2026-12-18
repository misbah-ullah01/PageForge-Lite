#include "extendible_hash.h"

#include <algorithm>
#include <sstream>

namespace pageforge {

ExtendibleHash::ExtendibleHash()
    : global_depth_(1), next_page_id_(3) {
    buckets_.push_back(Bucket{1, 1, {}});
    buckets_.push_back(Bucket{2, 1, {}});
    directory_ = {0, 1};
}

std::size_t ExtendibleHash::DirectoryIndex(int key) const {
    std::size_t mask = (1ULL << global_depth_) - 1ULL;
    return static_cast<std::size_t>(key) & mask;
}

void ExtendibleHash::RecordPageAccess(PageId page_id, AccessType type) {
    access_log_.push_back(TraceEntry{page_id, type});
}

bool ExtendibleHash::Get(int key) {
    RecordPageAccess(0, AccessType::Read);
    std::size_t dir_idx = DirectoryIndex(key);
    const Bucket& bucket = buckets_[directory_[dir_idx]];
    RecordPageAccess(bucket.page_id, AccessType::Read);

    bool found = std::find(bucket.keys.begin(), bucket.keys.end(), key) != bucket.keys.end();
    if (found) {
        ++gets_found_;
    }
    return found;
}

void ExtendibleHash::Insert(int key) {
    while (true) {
        RecordPageAccess(0, AccessType::Read);
        std::size_t dir_idx = DirectoryIndex(key);
        std::size_t bucket_idx = directory_[dir_idx];
        Bucket& bucket = buckets_[bucket_idx];

        if (std::find(bucket.keys.begin(), bucket.keys.end(), key) != bucket.keys.end()) {
            RecordPageAccess(bucket.page_id, AccessType::Write);
            return;
        }

        if (bucket.keys.size() < kBucketCapacity) {
            bucket.keys.push_back(key);
            RecordPageAccess(bucket.page_id, AccessType::Write);
            return;
        }

        SplitBucket(bucket_idx);
    }
}

bool ExtendibleHash::Delete(int key) {
    RecordPageAccess(0, AccessType::Read);
    std::size_t dir_idx = DirectoryIndex(key);
    Bucket& bucket = buckets_[directory_[dir_idx]];

    auto it = std::find(bucket.keys.begin(), bucket.keys.end(), key);
    if (it != bucket.keys.end()) {
        RecordPageAccess(bucket.page_id, AccessType::Write);
        bucket.keys.erase(it);
        return true;
    }

    RecordPageAccess(bucket.page_id, AccessType::Read);
    return false;
}

void ExtendibleHash::SplitBucket(std::size_t bucket_idx) {
    if (buckets_[bucket_idx].local_depth == global_depth_) {
        std::size_t old_size = directory_.size();
        directory_.resize(old_size * 2);
        for (std::size_t i = 0; i < old_size; ++i) {
            directory_[old_size + i] = directory_[i];
        }
        ++global_depth_;
        ++doublings_;
    }

    std::size_t old_local_depth = buckets_[bucket_idx].local_depth;
    PageId old_page_id = buckets_[bucket_idx].page_id;
    PageId new_page_id = next_page_id_++;

    Bucket new_bucket{new_page_id, old_local_depth + 1, {}};
    std::vector<int> remaining_keys;
    std::size_t split_bit = 1ULL << old_local_depth;

    for (int k : buckets_[bucket_idx].keys) {
        if (static_cast<std::size_t>(k) & split_bit) {
            new_bucket.keys.push_back(k);
        } else {
            remaining_keys.push_back(k);
        }
    }

    buckets_[bucket_idx].keys = std::move(remaining_keys);
    buckets_[bucket_idx].local_depth = old_local_depth + 1;

    std::size_t new_bucket_idx = buckets_.size();
    buckets_.push_back(std::move(new_bucket));

    for (std::size_t i = 0; i < directory_.size(); ++i) {
        if (directory_[i] == bucket_idx && (i & split_bit)) {
            directory_[i] = new_bucket_idx;
        }
    }

    ++splits_;
    RecordPageAccess(old_page_id, AccessType::Write);
    RecordPageAccess(new_page_id, AccessType::Write);
    RecordPageAccess(0, AccessType::Write);
}

ExtendibleHash::Stats ExtendibleHash::GetStats() const {
    return Stats{
        global_depth_,
        buckets_.size(),
        splits_,
        doublings_,
        gets_found_,
        access_log_.size(),
    };
}

std::string ExtendibleHash::StructureLine() const {
    Stats s = GetStats();
    std::ostringstream oss;
    oss << "hash," << s.global_depth << "," << s.num_buckets << ","
        << s.splits << "," << s.doublings << "," << s.gets_found << ","
        << s.total_accesses;
    return oss.str();
}

} // namespace pageforge
