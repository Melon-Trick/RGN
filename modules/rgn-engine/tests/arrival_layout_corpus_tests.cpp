#include <rgn/native_api.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/coordination/navigation_arrival_layout.h>

#include <algorithm>
#include <bit>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <exception>
#include <iostream>
#include <limits>
#include <memory>
#include <span>
#include <stdexcept>
#include <vector>

#include "arrival_layout_cases.h"

using namespace rgn;
namespace {
void require(bool ok, const char* message) {
    if (!ok)
        throw std::runtime_error(message);
}
NavigationArrivalLayoutParticipant participant(const RgnArrivalLayoutParticipant& value) {
    return {{value.start.x, value.start.y, value.start.z},
            {value.goal.x, value.goal.y, value.goal.z},
            {value.center_offset.x, value.center_offset.y, value.center_offset.z},
            value.radius,
            {value.up.x, value.up.y, value.up.z},
            value.arrival_tolerance,
            value.waypoint_tolerance};
}
bool closeValue(float a, float b) {
    return std::abs(a - b)
           <= 4 * std::numeric_limits<float>::epsilon() * std::max(1.F, std::abs(b));
}
std::uint64_t verifyGroup(std::span<const ArrivalLayoutCase> rows, std::uint64_t hash) {
    std::vector<NavigationArrivalLayoutParticipant> inputs;
    for (const auto& row : rows)
        inputs.push_back(participant(row.participant));
    for (std::size_t i = 0; i < rows.size(); ++i) {
        const auto& row = rows[i];
        const auto value = proposeNavigationArrivalRegion(
            NavigationArrivalLayoutAlgorithm::tangentGrid,
            std::span<const NavigationArrivalLayoutParticipant>{inputs},
            i,
            row.option,
            row.maximum_options,
            row.margin);
        RgnArrivalLayoutResult c = RGN_ARRIVAL_LAYOUT_RESULT_INIT;
        require(rgn_navigation_arrival_layout_propose(&rows.front().participant,
                                                      rows.size(),
                                                      sizeof(rows.front()),
                                                      i,
                                                      RGN_ARRIVAL_LAYOUT_TANGENT_GRID,
                                                      row.option,
                                                      row.maximum_options,
                                                      row.margin,
                                                      &c)
                    == RGN_NAVIGATION_SUCCESS,
                "C corpus transport");
        require(static_cast<unsigned>(value.status) == row.status && c.status == row.status
                    && c.has_subset == value.subset.has_value(),
                "shared frozen status");
        const Vec3 position = value.subset ? value.subset->position : Vec3{};
        const float tolerance = value.subset ? value.subset->tolerance : 0;
        require(std::bit_cast<std::uint32_t>(position.x)
                        == std::bit_cast<std::uint32_t>(c.position.x)
                    && std::bit_cast<std::uint32_t>(position.y)
                           == std::bit_cast<std::uint32_t>(c.position.y)
                    && std::bit_cast<std::uint32_t>(position.z)
                           == std::bit_cast<std::uint32_t>(c.position.z)
                    && std::bit_cast<std::uint32_t>(tolerance)
                           == std::bit_cast<std::uint32_t>(c.tolerance),
                "C/C++ bit-identical proposals");
        if (value.subset)
            require(closeValue(position.x, row.expected.x) && closeValue(position.y, row.expected.y)
                        && closeValue(position.z, row.expected.z) && tolerance == row.tolerance,
                    "frozen formula coordinates");
        hash = arrival_layout_hash_word(hash, c.status);
        hash = arrival_layout_hash_word(hash, c.has_subset);
        hash = arrival_layout_hash_float(hash, position.x);
        hash = arrival_layout_hash_float(hash, position.y);
        hash = arrival_layout_hash_float(hash, position.z);
        hash = arrival_layout_hash_float(hash, tolerance);
    }
    return hash;
}
struct FileCloser {
    void operator()(FILE* value) const {
        if (value)
            fclose(value);
    }
};
} // namespace
int main(int argc, char** argv) {
    try {
        require(argc == 2, "shared arrival corpus path");
        std::unique_ptr<FILE, FileCloser> file(fopen(argv[1], "r"));
        require(bool(file), "shared corpus opens");
        char header[512];
        require(fgets(header, sizeof(header), file.get()) != nullptr, "CSV header");
        unsigned groups{}, records{};
        std::uint64_t hash = UINT64_C(14695981039346656037);
        ArrivalLayoutCase first{};
        int fields{};
        while ((fields = read_arrival_layout_case(file.get(), &first)) == 23) {
            require(first.index == 0 && first.count > 0 && first.group == groups,
                    "complete ordered group");
            std::vector<ArrivalLayoutCase> rows(first.count);
            rows[0] = first;
            for (std::size_t i = 1; i < rows.size(); ++i)
                require(read_arrival_layout_case(file.get(), &rows[i]) == 23 && rows[i].index == i
                            && rows[i].group == first.group && rows[i].count == first.count,
                        "complete group records");
            hash = verifyGroup(rows, hash);
            records += first.count;
            ++groups;
        }
        require(fields == EOF && groups == 216 && records == 4968,
                "complete frozen corpus consumed");
        std::cout << "arrival_layout_groups=" << groups << " rows=" << records
                  << " fingerprint=" << hash << '\n';
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
    return 0;
}
