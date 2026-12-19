#include "trace_reader.h"

#include <fstream>
#include <sstream>
#include <stdexcept>

using namespace std;

namespace pageforge {

vector<TraceEntry> TraceReader::ReadFile(const string& filepath) {
    ifstream file(filepath);
    if (!file.is_open()) {
        throw runtime_error("TraceReader: failed to open trace file: " + filepath);
    }
    return ReadStream(file);
}

vector<TraceEntry> TraceReader::ReadStream(istream& input) {
    vector<TraceEntry> entries;
    string line;
    size_t line_number = 0;

    while (getline(input, line)) {
        ++line_number;

        const size_t first = line.find_first_not_of(" \t\r\n");
        if (first == string::npos || line[first] == '#') {
            continue;
        }

        istringstream line_stream(line.substr(first));
        PageId page_id = 0;
        string op;
        if (!(line_stream >> page_id >> op)) {
            throw runtime_error(
                "TraceReader: malformed trace entry at line " + to_string(line_number)
            );
        }

        AccessType access_type = AccessType::Read;
        if (op == "R") {
            access_type = AccessType::Read;
        } else if (op == "W") {
            access_type = AccessType::Write;
        } else {
            throw runtime_error(
                "TraceReader: invalid access type '" + op + "' at line " +
                to_string(line_number) + " (expected R or W)"
            );
        }

        entries.push_back(TraceEntry{page_id, access_type});
    }

    return entries;
}

} // namespace pageforge
