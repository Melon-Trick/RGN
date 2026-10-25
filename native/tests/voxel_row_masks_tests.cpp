#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/world/occupancy/volume_occupancy_view.h>
#include <rgn/world/spatial/paged_voxel_counter.h>
#include <rgn/world/spatial/paged_voxel_set.h>
#include <rgn/world/spatial/voxel_page_layout.h>

#include <array>
#include <cstdint>
#include <cstdlib>
#include <iostream>

namespace {

bool require(bool condition, const char* message) {
    if (!condition)
        std::cerr << message << '\n';
    return condition;
}

// Independent cell-by-cell oracle also checks that dynamic multiplicity is
// irrelevant to the union mask and that duplicate static/dynamic owners merge.
bool checkRows(const rgn::PagedVoxelSet& statics, const rgn::PagedVoxelCounter& dynamics) {
    using namespace rgn;
    const detail::VolumeOccupancyView view(statics, dynamics);
    for (std::int32_t z = 0; z < 17; ++z)
        for (std::int32_t y = 0; y < 19; ++y)
            for (std::int32_t x = 0; x < 24; x += VoxelPageLayout::width) {
                VoxelPageLayout::RowMask staticMask{};
                VoxelPageLayout::RowMask dynamicMask{};
                for (std::int32_t offset = 0; offset < VoxelPageLayout::width; ++offset) {
                    const Int3 cell{x + offset, y, z};
                    const auto bit = static_cast<VoxelPageLayout::RowMask>(1U << offset);
                    if (statics.contains(cell))
                        staticMask |= bit;
                    if (dynamics.value(cell) > 0)
                        dynamicMask |= bit;
                }
                if (!require(statics.occupiedRowMask({x, y, z}) == staticMask
                                 && dynamics.occupiedRowMask({x, y, z}) == dynamicMask
                                 && view.occupiedRowMask({x, y, z})
                                        == static_cast<VoxelPageLayout::RowMask>(staticMask
                                                                               | dynamicMask),
                             "row masks must equal eight independent cell lookups"))
                    return false;
            }
    return true;
}

bool mutationsAndSnapshots() {
    using namespace rgn;
    PagedVoxelSet statics;
    PagedVoxelCounter dynamics;
    bool ok = checkRows(statics, dynamics);
    constexpr std::array<Int3, 8> cells{
        {{0, 0, 0}, {7, 7, 7}, {8, 8, 8}, {15, 15, 15},
         {16, 16, 16}, {23, 18, 16}, {8, 7, 15}, {15, 8, 7}}};
    for (const auto cell : cells) {
        ok &= require(statics.insert(cell), "static insert must be admitted");
        dynamics.increment(cell);
        dynamics.increment(cell);
    }
    const auto staticSnapshot = statics;
    const auto dynamicSnapshot = dynamics;
    const detail::VolumeOccupancyView snapshot(staticSnapshot, dynamicSnapshot);
    ok &= checkRows(statics, dynamics);
    for (const auto cell : cells) {
        ok &= require(statics.erase(cell) == 1 && dynamics.decrement(cell),
                      "removing one dynamic owner must leave the other owner");
        ok &= require(dynamics.value(cell) == 1, "dynamic count must remain one");
    }
    ok &= checkRows(statics, dynamics) && checkRows(staticSnapshot, dynamicSnapshot);
    for (const auto cell : cells)
        ok &= require(dynamics.decrement(cell), "last dynamic owner must be removable");
    ok &= require(statics.pageCount() == 0 && dynamics.size() == 0,
                  "empty pages and counters must be retired");
    ok &= checkRows(statics, dynamics);
    for (const auto cell : cells) {
        const auto rowX = (cell.x / VoxelPageLayout::width) * VoxelPageLayout::width;
        const auto bit = static_cast<VoxelPageLayout::RowMask>(
            1U << (cell.x % VoxelPageLayout::width));
        ok &= require((snapshot.occupiedRowMask({rowX, cell.y, cell.z}) & bit) != 0,
                      "old borrowed snapshot must preserve all original rows");
    }
    return ok;
}

bool differential() {
    using namespace rgn;
    PagedVoxelSet statics;
    PagedVoxelCounter dynamics;
    std::uint32_t random = 177;
    const auto next = [&] {
        random = random * 1664525U + 1013904223U;
        return random;
    };
    for (int mutation = 0; mutation < 6000; ++mutation) {
        const Int3 cell{static_cast<std::int32_t>(next() % 24),
                       static_cast<std::int32_t>(next() % 19),
                       static_cast<std::int32_t>(next() % 17)};
        switch ((next() >> 16U) % 4) {
        case 0: static_cast<void>(statics.insert(cell)); break;
        case 1: static_cast<void>(statics.erase(cell)); break;
        case 2: dynamics.increment(cell); break;
        default: static_cast<void>(dynamics.decrement(cell)); break;
        }
        if (mutation % 100 == 0 && !checkRows(statics, dynamics))
            return false;
    }
    std::cout << "random_mutations=6000 row_oracle_checks=59109\n";
    return checkRows(statics, dynamics);
}

} // namespace

int main() {
    const bool snapshotsOk = mutationsAndSnapshots();
    const bool differentialOk = differential();
    return snapshotsOk && differentialOk ? EXIT_SUCCESS : EXIT_FAILURE;
}
