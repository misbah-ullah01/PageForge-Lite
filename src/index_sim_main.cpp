#include "arc_policy.h"
#include "clock_policy.h"
#include "extendible_hash.h"
#include "index_base.h"
#include "policy.h"
#include "trace_reader.h"

#if __has_include("bplus_tree.h")
#include "bplus_tree.h"
#define PAGEFORGE_HAS_BPLUSTREE 1
#else
#define PAGEFORGE_HAS_BPLUSTREE 0
#endif

#if __has_include("lru_policy.h")
#include "lru_policy.h"
#define PAGEFORGE_HAS_LRU 1
#else
#define PAGEFORGE_HAS_LRU 0
#endif

#if __has_include("lru2_policy.h")
#include "lru2_policy.h"
#define PAGEFORGE_HAS_LRU2 1
#else
#define PAGEFORGE_HAS_LRU2 0
#endif

#include <cctype>
#include <cstddef>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>

namespace {

using namespace pageforge;

std::vector<IndexOp> ReadOpsFile(const std::string& filepath) {
    std::ifstream in(filepath);
    if (!in) {
        throw std::runtime_error("Failed to open ops file: " + filepath);
    }

    std::vector<IndexOp> ops;
    std::string line;
    std::size_t line_no = 0;

    while (std::getline(in, line)) {
        ++line_no;
        std::size_t first = 0;
        while (first < line.size() &&
               std::isspace(static_cast<unsigned char>(line[first]))) {
            ++first;
        }
        if (first == line.size() || line[first] == '#') {
            continue;
        }

        std::istringstream iss(line.substr(first));
        char op_char = '\0';
        if (!(iss >> op_char)) {
            continue;
        }

        IndexOp op{};
        if (op_char == 'I') {
            op.type = IndexOpType::Insert;
            if (!(iss >> op.key)) {
                throw std::runtime_error("Malformed Insert at line " + std::to_string(line_no));
            }
        } else if (op_char == 'G') {
            op.type = IndexOpType::Get;
            if (!(iss >> op.key)) {
                throw std::runtime_error("Malformed Get at line " + std::to_string(line_no));
            }
        } else if (op_char == 'D') {
            op.type = IndexOpType::Delete;
            if (!(iss >> op.key)) {
                throw std::runtime_error("Malformed Delete at line " + std::to_string(line_no));
            }
        } else if (op_char == 'S') {
            op.type = IndexOpType::RangeScan;
            if (!(iss >> op.key >> op.hi)) {
                throw std::runtime_error("Malformed RangeScan at line " + std::to_string(line_no));
            }
        } else {
            throw std::runtime_error("Unknown operation '" + std::string(1, op_char) +
                                     "' at line " + std::to_string(line_no));
        }
        ops.push_back(op);
    }

    return ops;
}

std::unique_ptr<Policy> CreatePolicy(const std::string& name, std::size_t frames) {
    if (name == "clock") {
        return std::make_unique<ClockPolicy>(frames);
    }
    if (name == "arc") {
        return std::make_unique<ARCPolicy>(frames);
    }
#if PAGEFORGE_HAS_LRU
    if (name == "lru") {
        return std::make_unique<LRUPolicy>(frames);
    }
#endif
#if PAGEFORGE_HAS_LRU2
    if (name == "lru2") {
        return std::make_unique<LRU2Policy>(frames);
    }
#endif
    throw std::runtime_error("Unsupported or unavailable policy: " + name);
}

struct SimStats {
    std::size_t hits = 0;
    std::size_t misses = 0;
    std::size_t evictions = 0;
    std::size_t writebacks = 0;
};

SimStats SimulateBufferPool(Policy& policy,
                            std::size_t frames,
                            const std::vector<TraceEntry>& accesses) {
    SimStats stats;
    std::unordered_map<PageId, bool> dirty;

    for (const auto& entry : accesses) {
        const bool is_write = (entry.type == AccessType::Write);
        auto it = dirty.find(entry.page_id);
        if (it != dirty.end()) {
            ++stats.hits;
            if (is_write) {
                it->second = true;
            }
            policy.RecordAccess(entry.page_id);
        } else {
            ++stats.misses;
            policy.OnMiss(entry.page_id);
            if (dirty.size() >= frames) {
                const PageId victim = policy.Evict();
                ++stats.evictions;
                if (dirty[victim]) {
                    ++stats.writebacks;
                }
                dirty.erase(victim);
                policy.Remove(victim);
            }
            dirty[entry.page_id] = is_write;
            policy.RecordAccess(entry.page_id);
        }
    }

    return stats;
}

template <typename IndexT>
void ExecuteOps(IndexT& index, const std::vector<IndexOp>& ops, bool allow_range_scan) {
    for (const auto& op : ops) {
        switch (op.type) {
            case IndexOpType::Insert:
                index.Insert(op.key);
                break;
            case IndexOpType::Get:
                index.Get(op.key);
                break;
            case IndexOpType::Delete:
                index.Delete(op.key);
                break;
            case IndexOpType::RangeScan:
                if (!allow_range_scan) {
                    throw std::runtime_error("RangeScan is only supported on btree");
                }
#if PAGEFORGE_HAS_BPLUSTREE
                if constexpr (std::is_same_v<IndexT, BPlusTree>) {
                    index.RangeScan(op.key, op.hi);
                }
#endif
                break;
        }
    }
}

void PrintUsage(const char* prog) {
    std::cerr << "Usage: " << prog
              << " <ops_file> <hash|btree> <frames> <policy> [--dump]\n";
}

} // namespace

int main(int argc, char* argv[]) {
    if (argc < 5 || argc > 6) {
        PrintUsage(argv[0]);
        return 1;
    }

    const std::string ops_file = argv[1];
    const std::string index_type = argv[2];
    std::size_t frames = 0;
    try {
        frames = std::stoull(argv[3]);
    } catch (const std::exception&) {
        std::cerr << "Invalid frame count: " << argv[3] << '\n';
        return 1;
    }
    if (frames == 0) {
        std::cerr << "Frame count must be greater than 0.\n";
        return 1;
    }

    const std::string policy_name = argv[4];
    bool dump = false;
    if (argc == 6) {
        if (std::string(argv[5]) != "--dump") {
            PrintUsage(argv[0]);
            return 1;
        }
        dump = true;
    }

    try {
        const auto ops = ReadOpsFile(ops_file);
        auto policy = CreatePolicy(policy_name, frames);

        std::string structure_line;
        std::vector<TraceEntry> accesses;

        if (index_type == "hash") {
            ExtendibleHash index;
            ExecuteOps(index, ops, false);
            structure_line = index.StructureLine();
            accesses = index.AccessLog();
        } else if (index_type == "btree") {
#if PAGEFORGE_HAS_BPLUSTREE
            BPlusTree index;
            ExecuteOps(index, ops, true);
            structure_line = index.StructureLine();
            accesses = index.AccessLog();
#else
            throw std::runtime_error("BPlusTree is not implemented yet.");
#endif
        } else {
            throw std::runtime_error("Unknown index type: " + index_type);
        }

        if (dump) {
            PageAccessLogger::Dump(accesses, std::cout);
        }

        const SimStats stats = SimulateBufferPool(*policy, frames, accesses);
        const std::size_t total = stats.hits + stats.misses;
        const double hit_ratio =
            total > 0 ? static_cast<double>(stats.hits) / static_cast<double>(total) : 0.0;

        std::cout << structure_line << '\n';
        std::cout << policy_name << ',' << frames << ',' << stats.hits << ','
                  << stats.misses << ',' << stats.evictions << ','
                  << stats.writebacks << ',' << std::fixed << std::setprecision(4)
                  << hit_ratio << '\n';
    } catch (const std::exception& ex) {
        std::cerr << "Error: " << ex.what() << '\n';
        return 1;
    }

    return 0;
}
