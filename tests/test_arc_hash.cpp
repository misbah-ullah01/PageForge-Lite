#include "arc_policy.h"
#include "extendible_hash.h"
#include "trace_reader.h"

#include <cassert>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <unordered_set>
#include <vector>

namespace {

void TestArcTinyTrace() {
    auto entries = pageforge::TraceReader::ReadFile("student_traces/traces/tiny.trace");
    const std::size_t capacity = 3;
    pageforge::ARCPolicy arc(capacity);
    std::unordered_set<pageforge::PageId> resident;

    std::size_t hits = 0;
    std::size_t misses = 0;
    std::size_t evictions = 0;
    std::size_t writes = 0;

    for (const auto& e : entries) {
        if (e.type == pageforge::AccessType::Write) {
            ++writes;
        }
        if (resident.count(e.page_id)) {
            ++hits;
            arc.RecordAccess(e.page_id);
        } else {
            ++misses;
            arc.OnMiss(e.page_id);
            if (resident.size() == capacity) {
                pageforge::PageId victim = arc.Evict();
                arc.Remove(victim);
                resident.erase(victim);
                ++evictions;
            }
            resident.insert(e.page_id);
            arc.RecordAccess(e.page_id);
        }
    }

    double hit_rate = static_cast<double>(hits) / static_cast<double>(hits + misses);
    std::ostringstream oss;
    oss << "arc," << capacity << "," << hits << "," << misses << ","
        << evictions << "," << writes << ","
        << std::fixed << std::setprecision(4) << hit_rate;

    std::string result = oss.str();
    std::cout << "ARC tiny.trace: " << result << "\n";
    assert(result == "arc,3,6,18,15,4,0.2500");
}

void TestExtendibleHashTinyOps() {
    pageforge::ExtendibleHash hash;
    std::ifstream ops_in("student_traces/traces/idx_tiny_hash.ops");
    assert(ops_in.is_open());

    std::string line;
    while (std::getline(ops_in, line)) {
        if (line.empty() || line[0] == '#') {
            continue;
        }
        std::istringstream iss(line);
        char op = 0;
        int key = 0;
        iss >> op >> key;
        if (op == 'I') {
            hash.Insert(key);
        } else if (op == 'G') {
            hash.Get(key);
        } else if (op == 'D') {
            hash.Delete(key);
        }
    }

    std::string struct_line = hash.StructureLine();
    std::cout << "Hash structure: " << struct_line << "\n";
    assert(struct_line == "hash,3,4,2,2,1,30");

    std::ifstream exp_in("student_traces/expected/idx_tiny_hash_page_accesses.txt");
    assert(exp_in.is_open());
    std::vector<std::string> expected_lines;
    while (std::getline(exp_in, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        if (line.empty() || line[0] == '#') {
            continue;
        }
        expected_lines.push_back(line);
    }

    const auto& log = hash.AccessLog();
    assert(log.size() == expected_lines.size());
    for (std::size_t i = 0; i < log.size(); ++i) {
        std::string actual = std::to_string(log[i].page_id) + " " +
                             (log[i].type == pageforge::AccessType::Read ? "R" : "W");
        if (actual != expected_lines[i]) {
            std::cerr << "Mismatch at line " << i << ": expected '"
                      << expected_lines[i] << "', got '" << actual << "'\n";
            assert(false);
        }
    }
    std::cout << "Hash --dump matches expected (" << log.size() << " accesses).\n";
}

} // namespace

int main() {
    TestArcTinyTrace();
    TestExtendibleHashTinyOps();
    std::cout << "All ARC and ExtendibleHash tests passed!\n";
    return 0;
}
