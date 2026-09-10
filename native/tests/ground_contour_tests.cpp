#include <cstddef>
#include <cstdlib>
#include <iostream>

#include "ground_builder.h"
#include "ground_builder_allocation.h"
#include "ground_builder_contours_internal.h"

namespace {
int allocationBudget = -1;
int liveAllocations = 0;
int allocationCount = 0;

void* trackedAllocate(std::size_t size, btsGroundBuildAllocHint) {
    if (allocationBudget == 0)
        return nullptr;
    if (allocationBudget > 0)
        --allocationBudget;
    // NOLINTNEXTLINE(cppcoreguidelines-no-malloc): exercise the allocator callback contract.
    void* memory = std::malloc(size);
    if (memory != nullptr) {
        ++liveAllocations;
        ++allocationCount;
    }
    return memory;
}

void trackedFree(void* memory) {
    if (memory != nullptr)
        --liveAllocations;
    // NOLINTNEXTLINE(cppcoreguidelines-no-malloc): matching allocator callback.
    std::free(memory);
}

bool activeCell(int x, int z, bool islands) {
    if (islands)
        return x % 3 < 2 && z % 3 < 2;
    // Four separate holes exercise the growth of the bridged outline.
    return (x != 3 && x != 4 && x != 7 && x != 8) || (z != 3 && z != 4 && z != 7 && z != 8);
}

bool makeField(btsGroundBuildCompactHeightfield& field,
               bool islands,
               int width = 11,
               int height = 11) {
    const auto cells = static_cast<std::size_t>(width) * static_cast<std::size_t>(height);
    field.width = width;
    field.height = height;
    field.spanCount = static_cast<int>(cells);
    field.maxRegions = 1;
    field.cs = 1.0F;
    field.ch = 1.0F;
    field.bmax[0] = static_cast<float>(width);
    field.bmax[2] = static_cast<float>(height);
    field.cells = static_cast<btsGroundBuildCompactCell*>(btsGroundBuildAlloc(
        sizeof(btsGroundBuildCompactCell) * cells, BTS_GROUND_BUILD_ALLOC_PERM));
    field.spans = static_cast<btsGroundBuildCompactSpan*>(btsGroundBuildAlloc(
        sizeof(btsGroundBuildCompactSpan) * cells, BTS_GROUND_BUILD_ALLOC_PERM));
    field.areas =
        static_cast<unsigned char*>(btsGroundBuildAlloc(cells, BTS_GROUND_BUILD_ALLOC_PERM));
    if (field.cells == nullptr || field.spans == nullptr || field.areas == nullptr)
        return false;
    for (int z = 0; z < height; ++z) {
        for (int x = 0; x < width; ++x) {
            const int index = x + z * width;
            field.cells[index] = {};
            field.cells[index].index = static_cast<unsigned int>(index) & 0x00ffffffU;
            field.cells[index].count = 1;
            auto& span = field.spans[index];
            span = {};
            span.reg = activeCell(x, z, islands) ? 1 : 0;
            field.areas[index] = BTS_GROUND_BUILD_WALKABLE_AREA;
            for (int direction = 0; direction < 4; ++direction) {
                const int nx = x + btsGroundBuildGetDirOffsetX(direction);
                const int nz = z + btsGroundBuildGetDirOffsetZ(direction);
                const bool connected = nx >= 0 && nz >= 0 && nx < width && nz < height;
                btsGroundBuildSetCon(
                    span, direction, connected ? 0 : BTS_GROUND_BUILD_NOT_CONNECTED);
            }
        }
    }
    return true;
}

bool allocationFailuresRollBack(bool islands) {
    btsGroundBuildCompactHeightfield field;
    if (!makeField(field, islands))
        return false;
    btsGroundBuildContext context(false);
    allocationBudget = -1;
    allocationCount = 0;
    btsGroundBuildAllocSetCustom(trackedAllocate, trackedFree);
    bool ok = true;
    {
        btsGroundBuildContourSet output;
        ok = btsGroundBuildBuildContours(&context, field, 0.1F, 0, output, 0);
        int outlines = 0;
        int doubleArea = 0;
        for (int i = 0; i < output.nconts; ++i) {
            outlines += output.conts[i].nverts > 0 ? 1 : 0;
            const auto& contour = output.conts[i];
            for (int v = 0; v < contour.nverts; ++v) {
                const int next = (v + 1) % contour.nverts;
                const auto a = static_cast<std::ptrdiff_t>(v) * 4;
                const auto b = static_cast<std::ptrdiff_t>(next) * 4;
                doubleArea += contour.verts[a] * contour.verts[b + 2]
                              - contour.verts[b] * contour.verts[a + 2];
            }
        }
        ok = ok && outlines == (islands ? 16 : 1) && std::abs(doubleArea) == (islands ? 128 : 210);
    }
    const int successfulAllocationCount = allocationCount;
    ok = ok && liveAllocations == 0;
    for (int budget = 0; budget < successfulAllocationCount && ok; ++budget) {
        allocationBudget = budget;
        {
            btsGroundBuildContourSet output;
            output.maxError = 123.0F;
            const bool built = btsGroundBuildBuildContours(&context, field, 0.1F, 0, output, 0);
            ok = !built && output.conts == nullptr && output.nconts == 0
                 && output.maxError == 123.0F;
        }
        ok = ok && liveAllocations == 0;
        if (!ok)
            std::cerr << "Contour allocation rollback failed at budget " << budget << '\n';
    }
    btsGroundBuildAllocSetCustom(nullptr, nullptr);
    return ok;
}

bool removesConsecutiveDuplicates() {
    btsGroundBuildTempVector<int> points;
    const int vertices[] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0, 0, 2, 0, 2, 0, 0, 0, 2, 0};
    for (int value : vertices)
        points.push_back(value);
    btsGroundBuildContoursInternal::removeDegenerateSegments(points);
    return points.size() == 16;
}

bool regionScratchFailuresRollBack() {
    // Both sweep policies must free the first buffer if the second allocation fails,
    // and must not publish region IDs or metadata on either early failure.
    for (const bool layers : {false, true}) {
        for (const int budget : {0, 1}) {
            btsGroundBuildCompactHeightfield field;
            if (!makeField(field, false))
                return false;
            field.borderSize = 123;
            field.maxRegions = 99;
            btsGroundBuildContext context(false);
            allocationBudget = budget;
            allocationCount = 0;
            btsGroundBuildAllocSetCustom(trackedAllocate, trackedFree);
            const bool built = layers
                                   ? btsGroundBuildBuildLayerRegions(&context, field, 1, 0)
                                   : btsGroundBuildBuildRegionsMonotone(&context, field, 1, 0, 0);
            btsGroundBuildAllocSetCustom(nullptr, nullptr);
            if (built || liveAllocations != 0 || allocationCount != budget
                || field.borderSize != 123 || field.maxRegions != 99)
                return false;
            for (int z = 0; z < field.height; ++z) {
                for (int x = 0; x < field.width; ++x) {
                    if (field.spans[x + z * field.width].reg != (activeCell(x, z, false) ? 1 : 0))
                        return false;
                }
            }
        }
    }
    return true;
}

bool longContourCloses() {
    btsGroundBuildCompactHeightfield field;
    if (!makeField(field, false, 12000, 2))
        return false;
    btsGroundBuildContext context(false);
    btsGroundBuildContourSet output;
    return btsGroundBuildBuildContours(&context, field, 0.1F, 0, output, 0) && output.nconts == 1
           && output.conts[0].nverts == 4 && output.conts[0].nrverts == 24004;
}
} // namespace

int main() {
    const bool holes = allocationFailuresRollBack(false);
    const bool growth = allocationFailuresRollBack(true);
    const bool duplicates = removesConsecutiveDuplicates();
    const bool longContour = longContourCloses();
    const bool regions = regionScratchFailuresRollBack();
    if (!holes || !growth || !duplicates || !longContour || !regions)
        std::cerr << "Contour regression: holes=" << holes << " growth=" << growth
                  << " duplicates=" << duplicates << " long=" << longContour
                  << " regions=" << regions << '\n';
    return holes && growth && duplicates && longContour && regions ? EXIT_SUCCESS : EXIT_FAILURE;
}
