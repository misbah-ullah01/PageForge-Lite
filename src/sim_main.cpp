#include <cstddef>
#include <exception>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>

#include "arc_policy.h"
#include "buffer_pool.h"
#include "lru2_policy.h"
#include "lru_policy.h"
#include "policy.h"
#include "trace_reader.h"

#if defined(__has_include)
#if __has_include("clock_policy.h")
#include "clock_policy.h"
#define PAGEFORGE_HAS_CLOCK_POLICY 1
#endif
#endif

namespace {

std::unique_ptr<pageforge::Policy> CreatePolicy(const std::string& name, std::size_t frames) {
    if (name == "lru") {
        return std::make_unique<pageforge::LRUPolicy>();
    }
    if (name == "lru2") {
        return std::make_unique<pageforge::LRU2Policy>();
    }
    if (name == "arc") {
        return std::make_unique<pageforge::ARCPolicy>(frames);
    }
    if (name == "clock") {
#ifdef PAGEFORGE_HAS_CLOCK_POLICY
        return std::make_unique<pageforge::ClockPolicy>(frames);
#else
        throw std::runtime_error(
            "Clock policy is not yet linked in this build (awaiting clock_policy.h/.cpp)."
        );
#endif
    }
    throw std::invalid_argument(
        "Unknown policy '" + name + "' (expected: lru | clock | lru2 | arc)"
    );
}

} // namespace

int main(int argc, char* argv[]) {
    if (argc != 4) {
        std::cerr << "Usage: ./sim <trace_file> <frames> <policy>\n"
                  << "  policy = lru | clock | lru2 | arc\n";
        return 1;
    }

    try {
        const std::string trace_file = argv[1];
        const long long parsed_frames = std::stoll(argv[2]);
        if (parsed_frames <= 0) {
            throw std::invalid_argument("frames must be a positive integer");
        }
        const std::size_t frames = static_cast<std::size_t>(parsed_frames);
        const std::string policy_name = argv[3];

        auto policy = CreatePolicy(policy_name, frames);
        const auto trace = pageforge::TraceReader::ReadFile(trace_file);

        pageforge::BufferPool pool(frames, std::move(policy));
        pool.RunTrace(trace);

        std::cout << pool.FormatSummary(policy_name) << "\n";
        return 0;
    } catch (const std::exception& ex) {
        std::cerr << "Error: " << ex.what() << "\n";
        return 1;
    }
}
