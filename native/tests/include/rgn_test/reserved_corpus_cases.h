#pragma once

#include <rgn/navigation/foundation/navigation_types.h>

#include <array>
#include <cstddef>
#include <fstream>
#include <stdexcept>
#include <string>
#include <vector>

#include <rgn_test/csv_fields.h>

namespace rgn_test {
// Test-only immutable observations, not a scene-specific production policy.
// IDs describe the original eight selected queries per phase/provider. Coordinates
// are decimal round trips of binary32 observations; do not regenerate them from a seed.
struct ReservedCorpusCase {
    unsigned ordinal{}, phase{}, streamed{}, rawValid{};
    rgn::Vec3 start, goal, anchor, edit;
};

inline ReservedCorpusCase readReservedCorpusCase(std::string line) {
    if (!line.empty() && line.back() == '\r')
        line.pop_back();
    line.push_back('\n');
    char* cursor = line.data();
    ReservedCorpusCase row;
    bool valid = rgn_test_csv_unsigned(&cursor, ',', &row.ordinal)
                 && rgn_test_csv_unsigned(&cursor, ',', &row.phase)
                 && rgn_test_csv_unsigned(&cursor, ',', &row.streamed)
                 && rgn_test_csv_unsigned(&cursor, ',', &row.rawValid);
    const std::array fields{&row.start.x,
                            &row.start.y,
                            &row.start.z,
                            &row.goal.x,
                            &row.goal.y,
                            &row.goal.z,
                            &row.anchor.x,
                            &row.anchor.y,
                            &row.anchor.z,
                            &row.edit.x,
                            &row.edit.y,
                            &row.edit.z};
    for (const auto field : fields)
        valid = valid && rgn_test_csv_float(&cursor, field == &row.edit.z ? '\n' : ',', field);
    if (!valid || *cursor != '\0' || row.ordinal >= 8 || row.phase >= 2 || row.streamed >= 2
        || row.rawValid >= 2)
        throw std::runtime_error("invalid pinned reservation observation");
    return row;
}

inline std::vector<ReservedCorpusCase> readReservedCorpusCases(const std::string& filename) {
    std::ifstream input(filename);
    if (!input)
        throw std::runtime_error("cannot open pinned reservation observations");
    std::vector<ReservedCorpusCase> result;
    std::array<bool, 32> seen{};
    std::string line;
    while (std::getline(input, line)) {
        if (!line.empty() && line.front() == '#')
            continue;
        const auto row = readReservedCorpusCase(line);
        const auto index =
            std::size_t(row.phase) * 16 + std::size_t(row.streamed) * 8 + row.ordinal;
        if (seen[index] || (!result.empty() && row.edit != result.front().edit))
            throw std::runtime_error("duplicate observation or inconsistent pinned world edit");
        seen[index] = true;
        result.push_back(row);
    }
    if (!input.eof() || result.size() != seen.size())
        throw std::runtime_error("incomplete pinned reservation observations");
    return result;
}
} // namespace rgn_test
