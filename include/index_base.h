#pragma once

#include "trace_reader.h"

#include <string>
#include <vector>

namespace pageforge {

class IndexBase {
public:
    virtual ~IndexBase() = default;
    virtual bool Get(int key) = 0;
    virtual void Insert(int key) = 0;
    virtual bool Delete(int key) = 0;
    virtual std::string StructureLine() const = 0;
    virtual const std::vector<TraceEntry>& AccessLog() const = 0;
};

} // namespace pageforge
