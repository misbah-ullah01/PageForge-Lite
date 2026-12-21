#include "arc_policy.h"
#include "buffer_pool.h"
#include "bplus_tree.h"
#include "clock_policy.h"
#include "extendible_hash.h"
#include "lru2_policy.h"
#include "lru_policy.h"
#include "policy.h"

#include <fstream>
#include <iostream>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>

namespace {

std::unique_ptr<pageforge::Policy> CreatePolicy(
    const std::string& name, std::size_t frames) {
    if (name == "lru") return std::make_unique<pageforge::LRUPolicy>();
    if (name == "lru2") return std::make_unique<pageforge::LRU2Policy>();
    if (name == "arc") return std::make_unique<pageforge::ARCPolicy>(frames);
    if (name == "clock") return std::make_unique<pageforge::ClockPolicy>(frames);
    throw std::invalid_argument(
        "Unknown policy '" + name + "' (expected: lru | clock | lru2 | arc)");
}

} // namespace

int main(int argc, char* argv[]) {
    if (argc < 5 || argc > 6) {
        std::cerr << "Usage: ./index_sim <ops_file> <hash|btree> "
                     "<frames> <policy> [--dump]\n";
        return 1;
    }

    try {
        const std::string ops_file = argv[1];
        const std::string index_name = argv[2];
        const std::size_t frames = static_cast<std::size_t>(std::stoull(argv[3]));
        const std::string policy_name = argv[4];
        const bool dump = (argc == 6 && std::string(argv[5]) == "--dump");
        if (frames == 0) throw std::invalid_argument("frames must be positive");
        if (argc == 6 && !dump) throw std::invalid_argument("expected optional --dump");

        std::ifstream input(ops_file);
        if (!input) throw std::runtime_error("Could not open operations file: " + ops_file);

        pageforge::BufferPool pool(
            frames, CreatePolicy(policy_name, frames));

        if (index_name == "hash") {
            pageforge::ExtendibleHash hash;
            std::string line;
            while (std::getline(input, line)) {
                if (line.empty() || line[0] == '#') continue;
                std::istringstream iss(line);
                char op;
                int key;
                iss >> op;
                if (op == 'I' || op == 'G' || op == 'D') {
                    iss >> key;
                    if (op == 'I') hash.Insert(key);
                    if (op == 'G') hash.Get(key);
                    if (op == 'D') hash.Delete(key);
                } else {
                    throw std::runtime_error("Invalid hash operation: " + line);
                }
            }
            if (dump) {
                for (const auto& entry : hash.AccessLog()) {
                    std::cout << entry.page_id << " "
                              << (entry.type == pageforge::AccessType::Read ? "R" : "W") << "\n";
                }
            }
            std::cout << hash.StructureLine() << "\n";
            for (const auto& entry : hash.AccessLog()) {
                pool.Access(entry.page_id, entry.type);
            }
            std::cout << pool.FormatSummary(policy_name) << "\n";
            return 0;
        }

        if (index_name == "btree") {
            pageforge::BPlusTree btree;
            std::string line;
            while (std::getline(input, line)) {
                if (line.empty() || line[0] == '#') continue;
                std::istringstream iss(line);
                char op;
                iss >> op;
                if (op == 'I' || op == 'G' || op == 'D') {
                    int key;
                    iss >> key;
                    if (op == 'I') btree.Insert(key);
                    if (op == 'G') btree.Get(key);
                    if (op == 'D') btree.Delete(key);
                } else if (op == 'S') {
                    int low, high;
                    iss >> low >> high;
                    btree.Range(low, high);
                } else {
                    throw std::runtime_error("Invalid B+tree operation: " + line);
                }
            }
            if (dump) {
                for (const auto& entry : btree.AccessLog()) {
                    std::cout << entry.page_id << " "
                              << (entry.type == pageforge::AccessType::Read ? "R" : "W") << "\n";
                }
            }
            std::cout << btree.StructureLine() << "\n";
            for (const auto& entry : btree.AccessLog()) {
                pool.Access(entry.page_id, entry.type);
            }
            std::cout << pool.FormatSummary(policy_name) << "\n";
            return 0;
        }

        throw std::invalid_argument("Unknown index '" + index_name + "' (expected: hash | btree)");
    } catch (const std::exception& ex) {
        std::cerr << "Error: " << ex.what() << "\n";
        return 1;
    }
}
