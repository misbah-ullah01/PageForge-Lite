#pragma once

#include <istream>
#include <string>
#include <vector>

#include "policy.h"

namespace pageforge {

enum class AccessType {
    Read,
    Write
};

struct TraceEntry {
    PageId page_id;
    AccessType type;
};

/**
 * Parses buffer pool trace files formatted as:
 *   <page_id> <R|W>
 *
 * Blank lines and lines whose first non-whitespace character is '#' are ignored.
 */
class TraceReader {
public:
    static std::vector<TraceEntry> ReadFile(const std::string& filepath);
    static std::vector<TraceEntry> ReadStream(std::istream& input);
};

} // namespace pageforge
