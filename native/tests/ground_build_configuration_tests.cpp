#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/navigation/ground/build/ground_build_configuration.h>
#include <rgn/navigation/ground/ground_navigation_provider.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/core/query_options.h>
#include <rgn/world/geometry/geometry_provider.h>
#include <rgn/world/geometry/triangle_soup.h>

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <functional>
#include <iostream>
#include <limits>
#include <vector>

#include "ground_builder.h"
#include "ground_builder_allocation.h"

namespace {
bool require(bool value, const char* message) {
    if (!value)
        std::cerr << message << '\n';
    return value;
}

int nativeAllocations{};
void* rejectNativeAllocation(std::size_t, rgnGroundBuildAllocHint) {
    ++nativeAllocations;
    return nullptr;
}
void freeNative(void* memory) {
    // NOLINTNEXTLINE(cppcoreguidelines-no-malloc): compatible with the existing default hook.
    std::free(memory);
}

class ObservedGeometry final : public rgn::GeometryProvider {
public:
    mutable int captures{};
    bool empty{};
    rgn::GroundBuildSettings* mutate{};
    void forEachTriangle(const std::function<void(const rgn::Triangle&)>& visitor) const override {
        ++captures;
        if (mutate != nullptr) {
            mutate->cellSize = 0;
            mutate->agentRadius = std::numeric_limits<float>::max();
        }
        if (!empty) {
            visitor({{0, 0, 0}, {32, 32, 0}, {0, 32, 0}});
            visitor({{0, 0, 0}, {32, 0, 0}, {32, 32, 0}});
        }
    }
};

rgn::GroundBuildSettings baseSettings() {
    rgn::GroundBuildSettings settings;
    settings.cellSize = 1;
    settings.cellHeight = 1;
    settings.maximumClimb = 0;
    settings.maximumJumpRise = 0;
    settings.maximumGeneratedLinks = 0;
    settings.minimumRegionSize = 0;
    settings.mergedRegionSize = 0;
    return settings;
}

std::vector<rgn::GroundBuildSettings> unsupportedSettings() {
    auto base = baseSettings();
    std::vector<rgn::GroundBuildSettings> result;
    const float huge = std::numeric_limits<float>::max();
    using Member = float rgn::GroundBuildSettings::*;
    for (Member member : {&rgn::GroundBuildSettings::agentRadius,
                          &rgn::GroundBuildSettings::agentHeight,
                          &rgn::GroundBuildSettings::maximumClimb,
                          &rgn::GroundBuildSettings::maximumEdgeLength}) {
        auto settings = base;
        settings.*member = huge;
        settings.maximumJumpRise = huge;
        result.push_back(settings);
        settings.*member = static_cast<float>(std::numeric_limits<int>::max());
        result.push_back(settings);
    }
    auto settings = base;
    settings.cellHeight = std::numeric_limits<float>::min();
    result.push_back(settings);
    settings = base;
    settings.cellSize = 2;
    settings.detailSampleDistance = huge;
    result.push_back(settings);
    settings = base;
    settings.cellHeight = 2;
    settings.detailSampleMaximumError = huge;
    result.push_back(settings);
    return result;
}

bool checkedSettings() {
    using namespace rgn::ground::build_detail;
    bool ok = true;
    for (const auto& settings : unsupportedSettings())
        ok &= require(!settings.valid() && !prepareBuildSettings(settings),
                      "unsupported derived settings must be refused before conversion");
    const float largest = std::nextafter(static_cast<float>(std::numeric_limits<int>::max()), 0.F);
    using Member = float rgn::GroundBuildSettings::*;
    for (Member member : {&rgn::GroundBuildSettings::agentRadius,
                          &rgn::GroundBuildSettings::agentHeight,
                          &rgn::GroundBuildSettings::maximumClimb,
                          &rgn::GroundBuildSettings::maximumEdgeLength}) {
        auto settings = baseSettings();
        settings.*member = largest;
        settings.maximumJumpRise = largest;
        ok &= require(settings.valid() && prepareBuildSettings(settings).has_value(),
                      "largest representable float index must not be clamped or rejected");
    }
    auto settings = baseSettings();
    for (int extent : {46340, 46341, 1000000000, std::numeric_limits<int>::max()}) {
        settings.minimumRegionSize = extent;
        settings.mergedRegionSize = extent;
        const auto prepared = prepareBuildSettings(settings);
        const auto expected = static_cast<std::int64_t>(extent) * static_cast<std::int64_t>(extent);
        ok &= require(settings.valid() && prepared && prepared->minimumRegionArea == expected
                          && prepared->mergedRegionArea == expected,
                      "complete public region extent domain must retain exact squared thresholds");
    }
    for (float cell : {.125F, .25F, 1.F, 2.F, 4.F}) {
        for (float height : {.25F, 1.5F, 2.F, 7.125F}) {
            for (float sample : {0.F, .5F, std::nextafter(.9F, 0.F), .9F, 6.F}) {
                settings = baseSettings();
                settings.cellSize = cell;
                settings.cellHeight = cell;
                settings.agentHeight = height;
                settings.agentRadius = height * .5F;
                settings.maximumClimb = height * .25F;
                settings.maximumJumpRise = height;
                settings.maximumEdgeLength = height * 2;
                settings.detailSampleDistance = sample;
                settings.detailSampleMaximumError = height;
                settings.minimumRegionSize = 3;
                settings.mergedRegionSize = 7;
                const auto q = prepareBuildSettings(settings);
                ok &= require(
                    q && q->walkableHeight == static_cast<int>(std::ceil(height / cell))
                        && q->walkableRadius == static_cast<int>(std::ceil((height * .5F) / cell))
                        && q->walkableClimb == static_cast<int>(std::floor((height * .25F) / cell))
                        && q->maximumEdgeLength == static_cast<int>((height * 2) / cell)
                        && q->minimumRegionArea == 9 && q->mergedRegionArea == 49
                        && q->detailSampleDistance == (sample < .9F ? 0.F : cell * sample)
                        && q->detailSampleMaximumError == cell * height,
                    "ordinary policy must retain every original arithmetic result");
            }
        }
    }
    return ok;
}

bool gridContracts() {
    using namespace rgn;
    bool ok = true;
    for (float scale : {.25F, 1.F, 4.F}) {
        for (float origin : {-17.125F, 0.F, 31.25F}) {
            for (float extent : {.125F, .49F, .5F, 1.49F, 1.5F, 17.25F, 64.F}) {
                auto settings = baseSettings();
                settings.cellSize = scale;
                const Aabb bounds{{origin * scale, -origin * scale, -scale},
                                  {(origin + extent) * scale, (5 - origin) * scale, scale}};
                const auto grid = ground::build_detail::prepareRasterGrid(bounds, settings);
                const float minimum[]{bounds.min.x, bounds.min.z, bounds.min.y};
                const float maximum[]{bounds.max.x, bounds.max.z, bounds.max.y};
                int width{}, depth{};
                rgnGroundBuildCalcGridSize(minimum, maximum, scale, &width, &depth);
                ok &= require((width > 0 && depth > 0)
                                  ? grid.status == GroundBuildStatus::success && grid.width == width
                                        && grid.depth == depth
                                  : grid.status == GroundBuildStatus::budgetExceeded,
                              "checked grid must preserve the old coverage primitive");
            }
        }
    }
    auto settings = baseSettings();
    settings.maximumCellCount = std::numeric_limits<std::size_t>::max();
    ok &=
        require(ground::build_detail::prepareRasterGrid({{0, 0, -1}, {32, 32, 3}}, settings).status
                    == GroundBuildStatus::success,
                "a large user quota remains supported for a representable actual grid");
    ok &= require(
        ground::build_detail::prepareRasterGrid({{0, 0, -1}, {50000, 50000, 3}}, settings).status
            == GroundBuildStatus::invalidInput,
        "cell product beyond native indices is unsupported even under a larger user quota");
    settings.maximumCellCount = 1;
    ok &=
        require(ground::build_detail::prepareRasterGrid({{0, 0, -1}, {32, 32, 3}}, settings).status
                    == GroundBuildStatus::budgetExceeded,
                "user cell quota keeps its typed budget refusal");
    return ok;
}

bool publicRefusalContracts() {
    using namespace rgn;
    const TriangleSoup floor(
        {{{0, 0, 0}, {32, 32, 0}, {0, 32, 0}}, {{0, 0, 0}, {32, 0, 0}, {32, 32, 0}}});
    const Aabb bounds{{0, 0, -1}, {32, 32, 4}};
    bool ok = true;
    for (auto mode : {GroundRegionPartitioning::watershed,
                      GroundRegionPartitioning::monotone,
                      GroundRegionPartitioning::layers}) {
        auto settings = baseSettings();
        settings.regionPartitioning = mode;
        GroundNavigationProvider provider;
        if (!require(static_cast<bool>(provider.build(floor, bounds, settings)), "control builds"))
            return false;
        const auto revision = provider.revision();
        const auto polygons = provider.field().polygonCount;
        for (auto unsupported : unsupportedSettings()) {
            unsupported.regionPartitioning = mode;
            ObservedGeometry geometry;
            nativeAllocations = 0;
            rgnGroundBuildAllocSetCustom(rejectNativeAllocation, freeNative);
            const auto result = provider.build(geometry, bounds, unsupported);
            rgnGroundBuildAllocSetCustom(nullptr, nullptr);
            ok &= require(result.status == GroundBuildStatus::invalidInput && nativeAllocations == 0
                              && geometry.captures == 0 && provider.revision() == revision
                              && provider.field().polygonCount == polygons,
                          "unsupported settings must refuse before geometry/native allocation and "
                          "preserve admission");
        }
        for (const bool budget : {false, true}) {
            settings.maximumCellCount = budget ? 1 : std::numeric_limits<std::size_t>::max();
            ObservedGeometry geometry;
            nativeAllocations = 0;
            rgnGroundBuildAllocSetCustom(rejectNativeAllocation, freeNative);
            const auto result = provider.build(geometry, {{0, 0, -1}, {50000, 50000, 4}}, settings);
            rgnGroundBuildAllocSetCustom(nullptr, nullptr);
            ok &= require(result.status
                                  == (budget ? GroundBuildStatus::budgetExceeded
                                             : GroundBuildStatus::invalidInput)
                              && geometry.captures == 1 && nativeAllocations == 0
                              && provider.revision() == revision,
                          "grid validation keeps capture order, typed refusal and admission");
        }
        ok &= require(static_cast<bool>(provider.findPath({8, 8, 0}, {24, 24, 0})),
                      "refusals must retain the original route");
    }
    return ok;
}
bool largeRegionContract() {
    using namespace rgn;
    const TriangleSoup floor(
        {{{0, 0, 0}, {32, 32, 0}, {0, 32, 0}}, {{0, 0, 0}, {32, 0, 0}, {32, 32, 0}}});
    const Aabb bounds{{0, 0, -1}, {32, 32, 4}};
    bool ok = true;
    for (auto mode : {GroundRegionPartitioning::watershed,
                      GroundRegionPartitioning::monotone,
                      GroundRegionPartitioning::layers}) {
        for (int extent : {46341, 1000000000, std::numeric_limits<int>::max()}) {
            auto settings = baseSettings();
            settings.regionPartitioning = mode;
            settings.minimumRegionSize = extent;
            GroundNavigationProvider provider;
            ok &= require(settings.valid()
                              && provider.build(floor, bounds, settings).status
                                     == GroundBuildStatus::emptySurface,
                          "large region minimum must apply its requested area instead of wrapping");
            settings.minimumRegionSize = 0;
            settings.mergedRegionSize = extent;
            ok &= require(
                settings.valid() && static_cast<bool>(provider.build(floor, bounds, settings))
                    && static_cast<bool>(provider.findPath({8, 8, 0}, {24, 24, 0})),
                "large merge threshold remains supported without an artificial policy cap");
        }
    }
    return ok;
}

bool frozenIntentContract() {
    using namespace rgn;
    bool ok = true;
    for (auto mode : {GroundRegionPartitioning::watershed,
                      GroundRegionPartitioning::monotone,
                      GroundRegionPartitioning::layers}) {
        auto request = baseSettings();
        request.regionPartitioning = mode;
        ObservedGeometry geometry;
        geometry.mutate = &request;
        GroundNavigationProvider provider;
        const auto result = provider.build(geometry, {{0, 0, -1}, {32, 32, 4}}, request);
        ok &= require(result && provider.valid() && geometry.captures == 1 && !request.valid(),
                      "geometry callback must not change the captured build intent");
        ok &= require(static_cast<bool>(provider.findPath({8, 8, 0}, {24, 24, 0})),
                      "captured intent must keep its original route");
        QueryOptions oversized;
        oversized.traversal.agentRadius = 2;
        ok &= require(provider.findPath({8, 8, 0}, {24, 24, 0}, oversized).status
                          == PathStatus::invalidRequest,
                      "published query policy must retain the same captured clearance");
    }
    return ok;
}
} // namespace

int main() {
    bool ok = checkedSettings();
    ok &= gridContracts();
    ok &= publicRefusalContracts();
    ok &= frozenIntentContract();
    ok &= largeRegionContract();
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
