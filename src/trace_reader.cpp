#include "trace_reader.h"

#include <fstream>
#include <sstream>
#include <stdexcept>

namespace pageforge {

std::vector<TraceEntry> TraceReader::ReadFile(const std::string& filepath) {
    std::ifstream file(filepath);
    if (!file.is_open()) {
        throw std::runtime_error("TraceReader: failed to open trace file: " + filepath);
    }
    return ReadStream(file);
}

std::vector<TraceEntry> TraceReader::ReadStream(std::istream& input) {
    std::vector<TraceEntry> entries;
    std::string line;
    std::size_t line_number = 0;

    while (std::getline(input, line)) {
        ++line_number;

        // Trim leading whitespace
        const std::size_t first = line.find_first_not_of(" \t\r\n");
        if (first == std::string::npos || line[first] == '#') {
            continue;
        }

        std::istringstream iss(line.substr(first));
        PageId page_id = 0;
        std::string op;
        if (!(iss >> page_id >> op)) {
            throw std::runtime_error(
                "TraceReader: malformed trace entry at line " + std::to_string(line_number)
            );
        }

        AccessType type = AccessType::Read;
        if (op == "R") {
            type = AccessType::Read;
        } else if (op == "W") {
            type = AccessType::Write;
        } else {
            throw std::runtime_error(
                "TraceReader: invalid access type '" + op + "' at line " +
                std::to_string(line_number) + " (expected R or W)"
            );
        }

        entries.push_back(TraceEntry{page_id, type});
    }

    return entries;
}

} // namespace pageforge
