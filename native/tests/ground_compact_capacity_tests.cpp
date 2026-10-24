#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/navigation/ground/ground_navigation_provider.h>
#include <rgn/world/geometry/triangle_soup.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <ground_builder.h>
#include <ground_builder_allocation.h>
#include <ground_builder_compact_capacity.h>
#include <iostream>
#include <vector>

namespace {
bool require(bool value, const char* message) {
    if (!value)
        std::cerr << message << '\n';
    return value;
}
// Stable borrowed lists; the raw fixture owns no allocator-backed pool. Columns
// may alias read-only lists for the prefix probe, avoiding a 16-million-span fixture.
struct RawField {
    rgnGroundBuildHeightfield field;
    std::vector<rgnGroundBuildSpan> spans;
    std::vector<rgnGroundBuildSpan*> columns;
    RawField(int count, int cells = 1)
        : spans(static_cast<std::size_t>(count)), columns(static_cast<std::size_t>(cells)) {
        for (int i = 0; i < count; ++i) {
            auto& span = spans[static_cast<std::size_t>(i)];
            span.smin = static_cast<std::uint16_t>(2 * i);
            span.smax = static_cast<std::uint16_t>(2 * i + 1);
            span.area = 1;
            span.next = i + 1 < count ? &spans[static_cast<std::size_t>(i) + 1U] : nullptr;
        }
        std::fill(columns.begin(), columns.end(), count == 0 ? nullptr : spans.data());
        field.width = cells;
        field.height = 1;
        field.cs = 1;
        field.ch = 1;
        field.spans = columns.data();
    }
    RawField(const RawField&) = delete;
    RawField& operator=(const RawField&) = delete;
    RawField(RawField&&) = delete;
    RawField& operator=(RawField&&) = delete;
    ~RawField() {
        field.spans = nullptr;
    }
};
int allocationCalls{};
int rejectedCall{};
void* allocate(std::size_t bytes, rgnGroundBuildAllocHint) {
    if (allocationCalls++ == rejectedCall)
        return nullptr;
    // NOLINTNEXTLINE(cppcoreguidelines-no-malloc): paired with the compatible default free hook.
    return std::malloc(bytes);
}
struct AllocationHook {
    explicit AllocationHook(int reject) {
        allocationCalls = 0;
        rejectedCall = reject;
        rgnGroundBuildAllocSetCustom(allocate, nullptr);
    }
    AllocationHook(const AllocationHook&) = delete;
    AllocationHook& operator=(const AllocationHook&) = delete;
    AllocationHook(AllocationHook&&) = delete;
    AllocationHook& operator=(AllocationHook&&) = delete;
    ~AllocationHook() {
        rgnGroundBuildAllocSetCustom(nullptr, nullptr);
    }
};
bool countContracts() {
    bool ok = true;
    rgnGroundBuildContext context(false);
    for (int count : {0, 1, 63, 64, 254, 255, 256, 257, 511}) {
        for (bool sparse : {false, true}) {
            RawField raw(count);
            if (sparse)
                for (std::size_t i = 0; i < raw.spans.size(); ++i)
                    if (i % 2 == 0)
                        raw.spans[i].area = RGN_GROUND_BUILD_NULL_AREA;
            const auto expected =
                std::count_if(raw.spans.begin(), raw.spans.end(), [](const auto& s) {
                    return s.area != RGN_GROUND_BUILD_NULL_AREA;
                });
            rgnGroundBuildCompactHeightfield compact;
            if (expected > 255) {
                AllocationHook hook(0);
                const auto result =
                    rgnGroundBuildBuildCompactHeightfield(&context, 1, 0, raw.field, compact);
                ok &= require(result == rgnGroundBuildCompactStatus::invalidInput
                                  && allocationCalls == 0 && compact.cells == nullptr
                                  && compact.width == 0 && compact.spanCount == 0,
                              "unrepresentable column must refuse before allocation or mutation");
                continue;
            }
            const auto result =
                rgnGroundBuildBuildCompactHeightfield(&context, 1, 0, raw.field, compact);
            ok &= require(result == rgnGroundBuildCompactStatus::success
                              && compact.spanCount == expected && compact.cells[0].count == expected
                              && compact.cells[0].index == 0,
                          "every representable column retains its exact count, including 255");
            int index{};
            for (const auto& span : raw.spans) {
                if (span.area == RGN_GROUND_BUILD_NULL_AREA)
                    continue;
                ok &= require(compact.spans[index].y == span.smax
                                  && compact.areas[index] == span.area,
                              "accepted span ordering, heights and area identities remain exact");
                ++index;
            }
        }
    }
    for (int reject : {0, 1, 2}) {
        RawField raw(3);
        rgnGroundBuildCompactHeightfield compact;
        AllocationHook hook(reject);
        ok &= require(rgnGroundBuildBuildCompactHeightfield(&context, 1, 0, raw.field, compact)
                          == rgnGroundBuildCompactStatus::allocationFailure,
                      "allocation refusal remains distinct from representation refusal");
    }
    return ok;
}
bool connectionContracts() {
    bool ok = true;
    rgnGroundBuildContext context(false);
    for (int count : {1, 62, 63, 64, 255}) {
        for (bool connected : {false, true}) {
            RawField raw(count, 2);
            auto other = raw.spans;
            if (!connected) {
                for (std::size_t i = 0; i < other.size(); ++i) {
                    other[i].smin = static_cast<std::uint16_t>(other[i].smin + 4096);
                    other[i].smax = static_cast<std::uint16_t>(other[i].smax + 4096);
                    other[i].next = i + 1 < other.size() ? &other[i + 1] : nullptr;
                }
                raw.columns[1] = other.data();
            }
            rgnGroundBuildCompactHeightfield compact;
            const auto result =
                rgnGroundBuildBuildCompactHeightfield(&context, 1, 0, raw.field, compact);
            const bool fits = !connected || count <= 63;
            ok &= require(
                result
                    == (fits ? rgnGroundBuildCompactStatus::success
                             : rgnGroundBuildCompactStatus::invalidInput),
                "refuse missing selected connections, never impose a blanket layer-count cap");
            if (!fits)
                continue;
            for (int i = 0; i < count; ++i) {
                const int expected = connected ? i : RGN_GROUND_BUILD_NOT_CONNECTED;
                ok &= require(rgnGroundBuildGetCon(compact.spans[i], 2) == expected
                                  && rgnGroundBuildGetCon(compact.spans[count + i], 0) == expected,
                              "accepted connectivity must retain every exact neighbor index");
            }
        }
    }
    return ok;
}
bool prefixContracts() {
    using namespace rgnGroundBuildCompactInternal;
    bool ok = true;
    const auto full = static_cast<int>(maximumCellIndex / maximumColumnSpanCount);
    RawField accepted(255, full + 1);
    ok &=
        require(prepareSpanCount(accepted.field)
                    == static_cast<int>(maximumCellIndex + maximumColumnSpanCount),
                "last representable start may have a representable count beyond the index maximum");
    RawField rejected(255, full + 2);
    ok &= require(!prepareSpanCount(rejected.field),
                  "next nonempty column must refuse an overflowing prefix");
    rejected.columns.back() = nullptr;
    ok &=
        require(prepareSpanCount(rejected.field) == prepareSpanCount(accepted.field),
                "trailing raw empty columns retain zero encoding and add no artificial total cap");
    rgnGroundBuildSpan blocked{};
    blocked.area = RGN_GROUND_BUILD_NULL_AREA;
    rejected.columns.back() = &blocked;
    ok &= require(prepareSpanCount(rejected.field) == prepareSpanCount(accepted.field),
                  "a trailing void-only raw list has no active prefix to encode");
    {
        RawField ordinary(1, 2);
        ordinary.columns.back() = &blocked;
        rgnGroundBuildContext context(false);
        rgnGroundBuildCompactHeightfield compact;
        ok &= require(rgnGroundBuildBuildCompactHeightfield(&context, 1, 0, ordinary.field, compact)
                              == rgnGroundBuildCompactStatus::success
                          && compact.spanCount == 1 && compact.cells[1].count == 0
                          && compact.cells[1].index == 0,
                      "void-only columns must retain canonical zero index/count");
    }
    RawField invalid(1);
    invalid.field.width = 50000;
    invalid.field.height = 50000;
    ok &= require(!prepareSpanCount(invalid.field),
                  "cell product overflow must refuse before dereferencing columns");
    invalid.field.width = -1;
    ok &= require(!prepareSpanCount(invalid.field),
                  "invalid dimensions must refuse before traversal");
    return ok;
}
bool rowWorkspaceContracts() {
    bool ok = true;
    rgnGroundBuildContext context(false);
    for (bool layers : {false, true}) {
        RawField raw(63, 2);
        rgnGroundBuildCompactHeightfield compact;
        if (!require(rgnGroundBuildBuildCompactHeightfield(&context, 1, 0, raw.field, compact)
                         == rgnGroundBuildCompactStatus::success,
                     "row growth fixture"))
            return false;
        {
            // src IDs, initial sweeps, previous IDs, then the first new sweep block.
            AllocationHook hook(3);
            const bool result =
                layers ? rgnGroundBuildBuildLayerRegions(&context, compact, 0, 0)
                       : rgnGroundBuildBuildRegionsMonotone(&context, compact, 0, 0, 0);
            ok &= require(!result && allocationCalls == 4 && compact.maxRegions == 0,
                          "row-workspace growth refusal must be returned without publication");
        }
        ok &= require(std::all_of(compact.spans,
                                  compact.spans + compact.spanCount,
                                  [](const auto& span) { return span.reg == 0; }),
                      "failed growth must not publish a partial region assignment");
        for (bool column : {false, true}) {
            RawField many(1, 33000);
            if (column) {
                many.field.width = 1;
                many.field.height = 33000;
            }
            rgnGroundBuildCompactHeightfield isolated;
            if (!require(rgnGroundBuildBuildCompactHeightfield(&context, 1, 0, many.field, isolated)
                             == rgnGroundBuildCompactStatus::success,
                         "region identity fixture"))
                return false;
            for (int i = 0; i < isolated.spanCount; ++i)
                for (int dir = 0; dir < 4; ++dir)
                    rgnGroundBuildSetCon(isolated.spans[i], dir, RGN_GROUND_BUILD_NOT_CONNECTED);
            const bool result =
                layers ? rgnGroundBuildBuildLayerRegions(&context, isolated, 0, 0)
                       : rgnGroundBuildBuildRegionsMonotone(&context, isolated, 0, 0, 0);
            ok &= require(
                !result && isolated.maxRegions == 0
                    && std::all_of(isolated.spans,
                                   isolated.spans + isolated.spanCount,
                                   [](const auto& span) { return span.reg == 0; }),
                "local/global region identities must refuse before aliasing the border tag");
        }
    }
    return ok;
}
rgn::GroundBuildSettings settings(float scale) {
    rgn::GroundBuildSettings value;
    value.cellSize = scale;
    value.cellHeight = scale;
    value.agentHeight = scale;
    value.agentRadius = 0;
    value.maximumClimb = 0;
    value.maximumJumpRise = 0;
    value.maximumGeneratedLinks = 0;
    value.maximumInspectionCells = 0;
    value.minimumRegionSize = 0;
    value.mergedRegionSize = 0;
    value.maximumEdgeLength = 0;
    value.detailSampleDistance = 0;
    return value;
}
rgn::TriangleSoup floors(int count, float scale, rgn::Vec3 origin) {
    std::vector<rgn::Triangle> result;
    for (int i = 0; i < count; ++i) {
        const float z = origin.z + static_cast<float>(3 * i) * scale;
        const rgn::Vec3 a{origin.x, origin.y, z};
        const rgn::Vec3 b{origin.x + 12 * scale, origin.y, z};
        const rgn::Vec3 c{origin.x + 12 * scale, origin.y + 12 * scale, z};
        const rgn::Vec3 d{origin.x, origin.y + 12 * scale, z};
        result.push_back({a, c, d});
        result.push_back({a, b, c});
    }
    return rgn::TriangleSoup(result);
}
bool publicContracts() {
    using namespace rgn;
    bool ok = true;
    for (auto mode : {GroundRegionPartitioning::watershed,
                      GroundRegionPartitioning::monotone,
                      GroundRegionPartitioning::layers}) {
        for (float scale : {.25F, 1.F, 4.F}) {
            const Vec3 origin{-17 * scale, 31 * scale, 5 * scale};
            auto policy = settings(scale);
            policy.regionPartitioning = mode;
            GroundNavigationProvider provider;
            const Aabb bounds{{origin.x, origin.y, origin.z - scale},
                              {origin.x + 12 * scale, origin.y + 12 * scale, origin.z + 4 * scale}};
            if (!require(
                    static_cast<bool>(provider.build(floors(1, scale, origin), bounds, policy)),
                    "single-floor control must build"))
                return false;
            const auto revision = provider.revision();
            const auto polygons = provider.field().polygonCount;
            auto stackedBounds = bounds;
            stackedBounds.max.z = origin.z + 774 * scale;
            for (int count : {64, 65, 257}) {
                const auto result =
                    provider.build(floors(count, scale, origin), stackedBounds, policy);
                ok &= require(
                    result.status == GroundBuildStatus::invalidInput
                        && provider.revision() == revision
                        && provider.field().polygonCount == polygons,
                    "unencodable columns/links refuse without replacing the published mesh");
            }
            GroundNavigationProvider boundary;
            const auto boundaryResult =
                boundary.build(floors(63, scale, origin), stackedBounds, policy);
            const float top = origin.z + 186 * scale;
            ok &= require(boundaryResult
                              && static_cast<bool>(boundary.findPath(
                                  {origin.x + 3 * scale, origin.y + 3 * scale, top},
                                  {origin.x + 9 * scale, origin.y + 9 * scale, top})),
                          "the last representable connected floor remains navigable");
            ok &= require(static_cast<bool>(provider.findPath(
                              {origin.x + 3 * scale, origin.y + 3 * scale, origin.z},
                              {origin.x + 9 * scale, origin.y + 9 * scale, origin.z})),
                          "old admitted route remains usable after representation refusal");
        }
    }
    return ok;
}
} // namespace
int main() {
    bool ok = countContracts();
    ok &= prefixContracts();
    ok &= connectionContracts();
    ok &= rowWorkspaceContracts();
    ok &= publicContracts();
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
