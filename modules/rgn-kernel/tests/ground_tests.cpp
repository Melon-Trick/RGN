// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/world/ground.h>
#include <rgn/planning/ground_search.h>
#include <rgn/planning/search_registry.h>
#include "support/tracking_resource.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <limits>
#include <queue>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
using namespace rgn;
using rgn_tests::TrackingResource;
constexpr std::size_t bytes = 1 << 25, cells = 1 << 20;
constexpr std::uint64_t credits = 2000000000;
void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
GroundSettings settings() {
    return {.5, .25, 2, .5, .5, 45, 1.3F, 12, 0, 0, 6, .0001};
}
Aabb bounds(Vec3 low = {-2, -1, -2}, Vec3 high = {22, 8, 22}) {
    return *Aabb::fromCorners(low, high);
}
GroundFrame frame() {
    return {{0, 0, 0}, GroundUpAxis::positiveY};
}
void floor(
    std::vector<Triangle>& out, double x0, double x1, double z0 = 0, double z1 = 20, double y = 0) {
    out.push_back({{x0, y, z0}, {x0, y, z1}, {x1, y, z1}});
    out.push_back({{x0, y, z0}, {x1, y, z1}, {x1, y, z0}});
}
std::vector<Triangle> floor() {
    std::vector<Triangle> out;
    floor(out, 0, 20);
    return out;
}
GroundBuildResult build(const std::vector<Triangle>& geometry,
                        TrackingResource& resource,
                        GroundSettings config = settings(),
                        GroundFrame coordinates = frame(),
                        Aabb envelope = bounds(),
                        SourceRevision revision = {17, 1}) {
    WorkBudget work(credits);
    RecastGroundBuilder builder;
    GroundBuilder& contract = builder;
    return contract.build(
        {geometry, coordinates, envelope, revision}, config, {bytes, bytes, cells}, work, resource);
}
void topology(const GroundMesh& mesh) {
    require(!mesh.vertices().empty() && !mesh.polygons().empty(), "empty topology");
    for (std::size_t p = 0; p < mesh.polygons().size(); ++p) {
        const auto& polygon = mesh.polygons()[p];
        require(polygon.cornerCount >= 3
                    && polygon.firstCorner + polygon.cornerCount <= mesh.corners().size()
                    && polygon.center.finite(),
                "polygon layout");
        for (const auto corner : mesh.corners().subspan(polygon.firstCorner, polygon.cornerCount)) {
            require(corner.vertex < mesh.vertices().size()
                        && mesh.vertices()[corner.vertex].finite(),
                    "invalid vertex");
            if (!corner.neighbor)
                continue;
            require(*corner.neighbor < mesh.polygons().size(), "invalid neighbor");
            const auto& reverse = mesh.polygons()[*corner.neighbor];
            bool reciprocal{};
            for (const auto neighbor :
                 mesh.corners().subspan(reverse.firstCorner, reverse.cornerCount))
                reciprocal = reciprocal || neighbor.neighbor == p;
            require(reciprocal, "nonreciprocal topology");
        }
    }
}
std::pair<SearchReport, std::vector<SearchPathStep>>
route(const GroundMesh& mesh, std::uint32_t start, std::uint32_t goal) {
    GroundSearchSpace source(
        mesh, goal, {mesh.revision().identity, mesh.revision().revision + goal + 1});
    WorkBudget work(credits);
    SearchRegistry registry;
    auto created = registry.create(searchAlgorithms::aStar,
                                   source,
                                   {start},
                                   work,
                                   {cells, cells, bytes},
                                   *std::pmr::new_delete_resource());
    require(created.query != nullptr, "query creation");
    auto report = created.query->advance(credits);
    std::vector<SearchPathStep> path(report.pathSize);
    if (report.status == SearchStatus::found)
        require(created.query->copyPath(path) == SearchCopyStatus::copied, "copy topology path");
    for (std::size_t index = 1; index < path.size(); ++index) {
        require(path[index].action && path[index].action->value < mesh.corners().size(),
                "route action missing");
        const auto& previous = mesh.polygons()[path[index - 1].state.value];
        const auto action = path[index].action->value;
        require(action >= previous.firstCorner
                    && action < previous.firstCorner + previous.cornerCount
                    && mesh.corners()[action].neighbor == path[index].state.value,
                "route has invented link");
    }
    return {report, std::move(path)};
}
std::pair<std::uint32_t, std::uint32_t> extremes(const GroundMesh& mesh) {
    auto polygons = mesh.polygons();
    const auto order = [](const GroundPolygon& a, const GroundPolygon& b) {
        return a.center.x < b.center.x;
    };
    return {static_cast<std::uint32_t>(std::min_element(polygons.begin(), polygons.end(), order)
                                       - polygons.begin()),
            static_cast<std::uint32_t>(std::max_element(polygons.begin(), polygons.end(), order)
                                       - polygons.begin())};
}
void topologyReuse() {
    TrackingResource resource;
    WorkBudget work(credits);
    RecastGroundBuilder builder;
    const auto source = floor();
    const GroundBuildInput original{source, frame(), bounds(), {17, 1}};
    const GroundBuildLimits limits{bytes, bytes, cells};
    const auto config = settings();
    auto first = builder.buildWithTopologyReuse(original, config, limits, work, resource, nullptr);
    require(first.mesh && !first.statistics.topologyReused, "build a local topology witness");

    const Vec3 offset{1024, 32, -64};
    auto translated = source;
    for (auto& triangle : translated) {
        triangle.a = triangle.a + offset;
        triangle.b = triangle.b + offset;
        triangle.c = triangle.c + offset;
    }
    const GroundBuildInput moved{
        translated, {offset, GroundUpAxis::positiveY}, original.localBounds, {18, 2}};
    const auto attempt = [&](const GroundBuildInput& input, const GroundSettings& options) {
        return builder.buildWithTopologyReuse(
            input, options, limits, work, resource, first.mesh.get());
    };
    const auto allocations = resource.allocations;
    const auto retained = resource.live;
    auto second = attempt(moved, config);
    require(second.mesh && second.statistics.topologyReused
                && second.mesh->vertices().data() == first.mesh->vertices().data()
                && second.mesh->polygons().data() == first.mesh->polygons().data()
                && second.mesh->corners().data() == first.mesh->corners().data()
                && second.mesh->frame().origin == offset
                && second.mesh->revision() == moved.revision && resource.live == retained
                && resource.allocations > allocations
                && second.statistics.work < first.statistics.work,
            "exact topology sharing publishes a fresh frame and does not duplicate retained bytes");
    const auto reuseAllocations = resource.allocations - allocations;
    const auto beforeRebuild = resource.allocations;
    auto rebuilt = builder.build(moved, config, limits, work, resource);
    require(rebuilt.mesh && !rebuilt.statistics.topologyReused
                && std::ranges::equal(rebuilt.mesh->vertices(), second.mesh->vertices())
                && std::ranges::equal(rebuilt.mesh->polygons(),
                                      second.mesh->polygons(),
                                      [](const GroundPolygon& a, const GroundPolygon& b) {
                                          return a.firstCorner == b.firstCorner
                                                 && a.cornerCount == b.cornerCount
                                                 && a.center == b.center;
                                      })
                && std::ranges::equal(rebuilt.mesh->corners(),
                                      second.mesh->corners(),
                                      [](const GroundCorner& a, const GroundCorner& b) {
                                          return a.vertex == b.vertex && a.neighbor == b.neighbor;
                                      }),
            "a translated hit has the same complete topology as a fresh build");
    std::printf(
        "ground-topology-probe triangles=%zu work=%llu/%llu alloc=%zu/%zu temporary=%zu/%zu retained=%zu/%zu\n",
        source.size(),
        static_cast<unsigned long long>(rebuilt.statistics.work),
        static_cast<unsigned long long>(second.statistics.work),
        resource.allocations - beforeRebuild,
        reuseAllocations,
        rebuilt.statistics.peakTemporaryBytes,
        second.statistics.peakTemporaryBytes,
        rebuilt.statistics.retainedBytes,
        second.statistics.retainedBytes);

    auto reordered = source;
    std::ranges::reverse(reordered);
    auto differentlyOrdered = original;
    differentlyOrdered.triangles = reordered;
    auto changedOrder = attempt(differentlyOrdered, config);
    auto changedBounds = original;
    changedBounds.localBounds = bounds({-2, -1, -2}, {22.5, 8, 22});
    auto changedGrid = attempt(changedBounds, config);
    auto changedSlope = config;
    changedSlope.maximumSlopeDegrees += 1;
    auto changedSettings = attempt(original, changedSlope);
    auto shiftedVertex = source;
    shiftedVertex.front().c.x = std::nextafter(20.0F, 21.0F);
    auto changedVertexInput = original;
    changedVertexInput.triangles = shiftedVertex;
    auto changedVertex = attempt(changedVertexInput, config);
    require(changedOrder.mesh && !changedOrder.statistics.topologyReused && changedGrid.mesh
                && !changedGrid.statistics.topologyReused && changedSettings.mesh
                && !changedSettings.statistics.topologyReused && changedVertex.mesh
                && !changedVertex.statistics.topologyReused,
            "ordering, bounds, settings and a one-ULP vertex change each require a fresh build");

    auto wrongFrame = moved;
    wrongFrame.frame = frame();
    require(attempt(wrongFrame, config).status == GroundBuildStatus::invalidInput,
            "a witness cannot bypass validation in the new frame");
    auto tightPrecision = config;
    tightPrecision.maximumInputError = 0;
    require(attempt(moved, tightPrecision).statistics.topologyReused,
            "a tighter precision policy can reuse topology after exact round-trip validation");
    auto imprecise = source;
    imprecise.front().a.x = .1;
    auto impreciseInput = original;
    impreciseInput.triangles = imprecise;
    require(attempt(impreciseInput, tightPrecision).status == GroundBuildStatus::precisionLoss,
            "a witness cannot bypass float conversion limits");

    TrackingResource isolated;
    auto otherOwner =
        builder.buildWithTopologyReuse(moved, config, limits, work, isolated, first.mesh.get());
    require(otherOwner.mesh && !otherOwner.statistics.topologyReused,
            "a different upstream resource builds an independently owned topology");

    WorkBudget noComparison(1);
    require(builder.buildWithTopologyReuse(
                       moved, config, limits, noComparison, resource, first.mesh.get())
                        .status
                    == GroundBuildStatus::workLimit
                && builder.buildWithTopologyReuse(
                              moved, config, {1, bytes, cells}, work, resource, first.mesh.get())
                           .status
                       == GroundBuildStatus::temporaryMemoryLimit
                && builder.buildWithTopologyReuse(
                              moved, config, {bytes, bytes, 0}, work, resource, first.mesh.get())
                           .status
                       == GroundBuildStatus::cellLimit,
            "work, temporary storage and cell caps apply before reuse");
    const auto meshBytes = rebuilt.statistics.retainedBytes;
    auto noWitnessRoom = builder.buildWithTopologyReuse(
        moved, config, {bytes, meshBytes, cells}, work, resource, first.mesh.get());
    require(noWitnessRoom.mesh && !noWitnessRoom.statistics.topologyReused
                && noWitnessRoom.statistics.retainedBytes == meshBytes,
            "a topology witness cannot exceed the new retained cap");
    WorkBudget buildOnly(rebuilt.statistics.work);
    auto noWitnessWork =
        builder.buildWithTopologyReuse(moved, config, limits, buildOnly, resource, nullptr);
    require(noWitnessWork.mesh && !buildOnly.exhausted()
                && noWitnessWork.statistics.retainedBytes == meshBytes,
            "a topology witness cannot exhaust a grant sufficient for the ordinary build");
    first.mesh.reset();
    topology(*second.mesh);
}

void generation() {
    topologyReuse();
    TrackingResource resource;
    auto input = floor();
    auto result = build(input, resource);
    require(result.status == GroundBuildStatus::built && result.mesh, "floor generation");
    topology(*result.mesh);
    input.clear();
    input.shrink_to_fit(); // candidate cannot borrow build geometry or WorkBudget.
    const auto [start, goal] = extremes(*result.mesh);
    require(route(*result.mesh, start, goal).first.status == SearchStatus::found,
            "connected floor");
    std::vector<Triangle> islands;
    floor(islands, 0, 8);
    floor(islands, 12, 20);
    auto disjoint = build(islands, resource);
    require(disjoint.status == GroundBuildStatus::built, "disjoint build");
    topology(*disjoint.mesh);
    const auto [a, b] = extremes(*disjoint.mesh);
    require(route(*disjoint.mesh, a, b).first.status == SearchStatus::noPath
                && route(*disjoint.mesh, b, a).first.status == SearchStatus::noPath,
            "gap received an invented jump");
    std::vector<Triangle> ring;
    floor(ring, 0, 7);
    floor(ring, 13, 20);
    floor(ring, 7, 13, 0, 7);
    floor(ring, 7, 13, 13, 20);
    auto hole = build(ring, resource);
    require(hole.status == GroundBuildStatus::built, "hole build");
    topology(*hole.mesh);
    const auto [left, right] = extremes(*hole.mesh);
    require(route(*hole.mesh, left, right).first.status == SearchStatus::found, "hole detour");
    require(build({}, resource).status == GroundBuildStatus::empty, "empty input status");
    auto invalid = floor();
    invalid[0].a.x = std::numeric_limits<double>::quiet_NaN();
    require(build(invalid, resource).status == GroundBuildStatus::invalidInput,
            "NaN input admitted");
    invalid = floor();
    invalid[0].c = invalid[0].a;
    require(build(invalid, resource).status == GroundBuildStatus::invalidInput,
            "degenerate triangle admitted");
    invalid = floor();
    invalid[0].a.x = -20;
    require(build(invalid, resource).status == GroundBuildStatus::invalidInput,
            "silent input clipping");
    for (const auto [width, depth] : {std::pair{12000., 8.}, std::pair{8., 12000.}}) {
        std::vector<Triangle> longFloor;
        floor(longFloor, 0, width, 0, depth);
        auto config = settings();
        config.cellSize = 1;
        config.bodyRadius = 0;
        config.maximumEdgeLengthCells = 0;
        auto longResult = build(
            longFloor, resource, config, frame(), bounds({-2, -1, -2}, {width + 2, 8, depth + 2}));
        require(longResult.status == GroundBuildStatus::built && longResult.mesh,
                "long Ground contour incomplete/refused");
        topology(*longResult.mesh);
        Vec3 low = longResult.mesh->vertices().front(), high = low;
        for (auto vertex : longResult.mesh->vertices()) {
            low.x = std::min(low.x, vertex.x);
            low.z = std::min(low.z, vertex.z);
            high.x = std::max(high.x, vertex.x);
            high.z = std::max(high.z, vertex.z);
        }
        require(high.x - low.x > width - 4 && high.z - low.z > depth - 4,
                "long Ground extent lost");
    }
    std::vector<Triangle> layers;
    for (int layer = 0; layer < 64; ++layer)
        floor(layers, 0, 4, 0, 4, layer * 2);
    auto config = settings();
    config.bodyHeight = .75;
    config.maximumClimb = 0;
    require(build(layers, resource, config, frame(), bounds({-1, -1, -1}, {5, 130, 5})).status
                == GroundBuildStatus::numericRange,
            "unrepresentable layer connections published a candidate");
}
void parameters() {
    TrackingResource resource;
    auto geometry = floor();
    auto config = settings();
    config.cellSize = 0;
    require(build(geometry, resource, config).status == GroundBuildStatus::invalidSettings,
            "zero cell size");
    config = settings();
    config.maximumSlopeDegrees = 90;
    require(build(geometry, resource, config).status == GroundBuildStatus::invalidSettings,
            "vertical slope setting");
    config = settings();
    config.maximumVerticesPerPolygon = 2;
    require(build(geometry, resource, config).status == GroundBuildStatus::invalidSettings,
            "two-corner polygons");
    config = settings();
    config.cellSize = .3;
    config.cellHeight = .2;
    auto effective = build(geometry, resource, config);
    require(effective.mesh
                && effective.mesh->settings().cellSize
                       == static_cast<double>(static_cast<float>(config.cellSize))
                && effective.mesh->settings().cellHeight
                       == static_cast<double>(static_cast<float>(config.cellHeight)),
            "effective discretization hidden");
    auto small = build(geometry, resource);
    config = settings();
    config.bodyRadius = 2;
    auto large = build(geometry, resource, config);
    require(small.mesh && large.mesh
                && large.statistics.radiusVoxels > small.statistics.radiusVoxels,
            "radius not consumed");
    const auto minX = [](const GroundMesh& mesh) {
        double result = std::numeric_limits<double>::infinity();
        for (auto vertex : mesh.vertices())
            result = std::min(result, vertex.x);
        return result;
    };
    require(minX(*large.mesh) > minX(*small.mesh), "radius did not erode topology");
    std::vector<Triangle> ramp{{{0, 0, 0}, {0, 0, 20}, {20, 8, 20}},
                               {{0, 0, 0}, {20, 8, 20}, {20, 8, 0}}};
    config = settings();
    config.maximumSlopeDegrees = 15;
    require(build(ramp, resource, config, frame(), bounds({-2, -1, -2}, {22, 12, 22})).status
                == GroundBuildStatus::empty,
            "steep ramp admitted");
    config.maximumSlopeDegrees = 60;
    require(build(ramp, resource, config, frame(), bounds({-2, -1, -2}, {22, 12, 22})).status
                == GroundBuildStatus::built,
            "walkable ramp refused");
    std::vector<Triangle> covered = floor();
    floor(covered, 0, 20, 0, 20, 1.5);
    auto tall = build(covered, resource);
    config = settings();
    config.bodyHeight = 1;
    auto shortBody = build(covered, resource, config);
    require(tall.mesh && shortBody.mesh
                && shortBody.mesh->polygons().size() > tall.mesh->polygons().size(),
            "head clearance not consumed");
    std::vector<Triangle> step;
    floor(step, 0, 10);
    floor(step, 10, 20, 0, 20, 1);
    config = settings();
    config.maximumClimb = .25;
    auto low = build(step, resource, config);
    require(low.mesh != nullptr, "step fixture");
    auto [a, b] = extremes(*low.mesh);
    require(route(*low.mesh, a, b).first.status == SearchStatus::noPath, "unclimbable step linked");
    config.maximumClimb = 1.25;
    auto high = build(step, resource, config);
    require(high.mesh != nullptr, "climb fixture");
    auto [c, d] = extremes(*high.mesh);
    require(route(*high.mesh, c, d).first.status == SearchStatus::found, "climb setting ignored");
    config = settings();
    config.maximumEdgeLengthCells = std::numeric_limits<int>::max();
    require(build(geometry, resource, config).status == GroundBuildStatus::numericRange,
            "contour edge square overflow admitted");
    config = settings();
    config.bodyHeight = .25;
    require(build(geometry, resource, config).status == GroundBuildStatus::invalidSettings,
            "backend minimum height ignored");
    config = settings();
    config.bodyHeight = 1024;
    require(build(geometry, resource, config).status == GroundBuildStatus::numericRange,
            "compact height truncation admitted");
    config = settings();
    config.cellSize = 1;
    require(build(geometry, resource, config, frame(), bounds({-1, -1, -1}, {50000, 4, 2})).status
                == GroundBuildStatus::numericRange,
            "contour diagonal square overflow admitted");
    config = settings();
    config.cellSize = 1e-13;
    config.cellHeight = 1e-13;
    config.bodyHeight = 1e-12;
    config.bodyRadius = 0;
    config.maximumClimb = 0;
    config.maximumInputError = 1e-18;
    const std::vector<Triangle> tiny{{{0, 0, 0}, {0, 0, 1e-12}, {1e-12, 0, 1e-12}}};
    require(build(tiny,
                  resource,
                  config,
                  frame(),
                  bounds({-1e-12, -1e-12, -1e-12}, {3e-12, 3e-12, 3e-12}))
                    .status
                == GroundBuildStatus::numericRange,
            "float normal underflow admitted");
}
void precision() {
    TrackingResource resource;
    const auto geometry = floor();
    auto base = build(geometry, resource);
    require(base.mesh != nullptr, "base frame");
    for (double translation : {1e12, 1e16})
        for (auto axis : {GroundUpAxis::positiveX,
                          GroundUpAxis::positiveY,
                          GroundUpAxis::positiveZ,
                          GroundUpAxis::negativeX,
                          GroundUpAxis::negativeY,
                          GroundUpAxis::negativeZ}) {
            GroundFrame coordinates({translation, -translation, translation}, axis);
            auto transformed = geometry;
            for (auto& triangle : transformed)
                for (auto* vertex : {&triangle.a, &triangle.b, &triangle.c})
                    *vertex = *coordinates.toWorld(*vertex);
            auto result = build(transformed, resource, settings(), coordinates);
            require(result.mesh && result.mesh->vertices().size() == base.mesh->vertices().size()
                        && result.mesh->corners().size() == base.mesh->corners().size(),
                    "frame changed topology size");
            topology(*result.mesh);
            for (std::size_t index = 0; index < base.mesh->vertices().size(); ++index)
                require(result.mesh->vertices()[index] == base.mesh->vertices()[index],
                        "large-world local precision");
            for (std::size_t index = 0; index < base.mesh->corners().size(); ++index)
                require(result.mesh->corners()[index].neighbor
                            == base.mesh->corners()[index].neighbor,
                        "frame changed connectivity");
        }
    auto exact = settings();
    exact.maximumInputError = 0;
    auto nonexact = geometry;
    nonexact[0].a.x = .1;
    require(build(nonexact, resource, exact).status == GroundBuildStatus::precisionLoss,
            "inexact float silently accepted");
    auto old = build(geometry, resource);
    auto changed = floor();
    changed.erase(changed.begin());
    auto newer = build(changed, resource, settings(), frame(), bounds(), {17, 2});
    require(old.mesh && newer.mesh && old.mesh->revision() == SourceRevision{17, 1}
                && newer.mesh->revision() == SourceRevision{17, 2},
            "revision/candidate replaced in place");
    require(build(geometry, resource, settings(), {{}, static_cast<GroundUpAxis>(99)}).status
                == GroundBuildStatus::invalidInput,
            "invalid up axis");
    auto scaled = geometry;
    for (auto& triangle : scaled)
        for (auto* vertex : {&triangle.a, &triangle.b, &triangle.c})
            *vertex = *vertex * 2.5;
    auto config = settings();
    config.cellSize *= 2.5;
    config.cellHeight *= 2.5;
    config.bodyHeight *= 2.5;
    config.bodyRadius *= 2.5;
    config.maximumClimb *= 2.5;
    auto result = build(scaled, resource, config, frame(), bounds({-5, -2.5, -5}, {55, 20, 55}));
    require(result.mesh && result.mesh->polygons().size() == base.mesh->polygons().size(),
            "scale changed model topology");
    auto [start, goal] = extremes(*base.mesh);
    auto expected = route(*base.mesh, start, goal).first;
    auto actual = route(*result.mesh, start, goal).first;
    require(actual.status == SearchStatus::found
                && std::abs(actual.cost - expected.cost * 2.5) < 1e-9,
            "scaled cost/units");
    auto reordered = geometry;
    std::reverse(reordered.begin(), reordered.end());
    auto reverseInput = build(reordered, resource);
    require(reverseInput.mesh && reverseInput.mesh->corners().size() == base.mesh->corners().size(),
            "triangle order lost topology");
}
void resources() {
    TrackingResource resource;
    auto geometry = floor();
    auto reference = build(geometry, resource);
    require(reference.mesh && reference.statistics.retainedBytes > 0
                && reference.statistics.peakTemporaryBytes > 0,
            "resource probe");
    const auto vertexCount = reference.mesh->vertices().size(),
               polygonCount = reference.mesh->polygons().size();
    const auto allocations = resource.allocations;
    require(resource.live == reference.statistics.retainedBytes,
            "temporary allocations survived build");
    reference.mesh.reset();
    require(resource.live == 0, "result lifetime leak");
    RecastGroundBuilder builder;
    const GroundBuildInput input{geometry, frame(), bounds(), {17, 1}};
    for (auto cap : {std::uint64_t{0}, std::uint64_t{1}, reference.statistics.work - 1}) {
        WorkBudget work(cap);
        auto result = builder.build(input, settings(), {bytes, bytes, cells}, work, resource);
        require(result.status == GroundBuildStatus::workLimit && !result.mesh && resource.live == 0,
                "work refusal/leak");
    }
    for (bool temporary : {false, true}) {
        const auto peak = temporary ? reference.statistics.peakTemporaryBytes
                                    : reference.statistics.peakRetainedBytes;
        for (auto cap : {std::size_t{0}, peak - 1, peak}) {
            WorkBudget work(credits);
            auto result = builder.build(input,
                                        settings(),
                                        {temporary ? cap : bytes, temporary ? bytes : cap, cells},
                                        work,
                                        resource);
            require(result.status
                        == (cap == peak ? GroundBuildStatus::built
                            : temporary ? GroundBuildStatus::temporaryMemoryLimit
                                        : GroundBuildStatus::retainedMemoryLimit),
                    "byte boundary attribution");
            result.mesh.reset();
            require(resource.live == 0, "byte refusal/result leak");
        }
    }
    WorkBudget work(credits);
    auto refused = builder.build(input, settings(), {bytes, bytes, 0}, work, resource);
    require(refused.status == GroundBuildStatus::cellLimit && resource.live == 0,
            "cell quota ignored");
    auto composed = builder.build(input, settings(), {bytes, bytes, cells}, work, resource);
    require(composed.mesh != nullptr, "composed build");
    const auto beforeSearch = work.used();
    GroundSearchSpace source(*composed.mesh, 0, {17, 23});
    SearchRegistry registry;
    auto query =
        registry.create(searchAlgorithms::aStar, source, {0}, work, {64, 64, 8192}, resource);
    require(query.query && query.query->advance(64).status == SearchStatus::found
                && work.used() > beforeSearch,
            "build/search did not share cumulative grant");
    query.query.reset();
    composed.mesh.reset();
    require(resource.live == 0, "composed owner leak");
    struct FailingResource final : std::pmr::memory_resource {
        void* do_allocate(std::size_t, std::size_t) override {
            throw std::runtime_error("host resource failure");
        }
        void do_deallocate(void*, std::size_t, std::size_t) override {}
        bool do_is_equal(const memory_resource& other) const noexcept override {
            return this == &other;
        }
    } throwing;
    WorkBudget hostWork(credits);
    require(builder.build(input, settings(), {bytes, bytes, cells}, hostWork, throwing).status
                == GroundBuildStatus::resourceFailure,
            "host resource exception escaped typed boundary");
    for (std::size_t boundary = 0; boundary <= allocations; ++boundary) {
        TrackingResource failing;
        failing.successfulLimit = boundary;
        WorkBudget grant(credits);
        auto result = builder.build(input, settings(), {bytes, bytes, cells}, grant, failing);
        require(result.status
                    == (boundary == allocations ? GroundBuildStatus::built
                                                : GroundBuildStatus::allocationFailure),
                "allocation cause");
        result.mesh.reset();
        require(failing.live == 0, "allocation boundary leak");
    }
    std::printf(
        "ground-probe vertices=%zu polygons=%zu temporary-peak=%zu retained=%zu control=%zu work=%llu\n",
        vertexCount,
        polygonCount,
        reference.statistics.peakTemporaryBytes,
        reference.statistics.retainedBytes,
        reference.statistics.controlBytes,
        static_cast<unsigned long long>(reference.statistics.work));
}
std::vector<Triangle> load(const char* path) {
    std::ifstream stream(path);
    require(stream.good(), "external OBJ unavailable");
    std::vector<Vec3> vertices;
    std::vector<Triangle> triangles;
    std::string line;
    while (std::getline(stream, line)) {
        std::istringstream parser(line);
        std::string kind;
        parser >> kind;
        if (kind == "v") {
            Vec3 point;
            parser >> point.x >> point.y >> point.z;
            require(!parser.fail(), "OBJ vertex");
            vertices.push_back(point);
        }
        if (kind == "f") {
            std::vector<std::size_t> face;
            std::string token;
            while (parser >> token) {
                const auto id = std::stoll(token.substr(0, token.find('/')));
                require(id > 0 && static_cast<std::size_t>(id) <= vertices.size(),
                        "OBJ positive face index");
                face.push_back(id - 1);
            }
            require(face.size() >= 3, "OBJ face");
            for (std::size_t index = 2; index < face.size(); ++index)
                triangles.push_back(
                    {vertices[face[0]], vertices[face[index - 1]], vertices[face[index]]});
        }
    }
    return triangles;
}
void consumption(const char* fixture, const char* output) {
    TrackingResource resource;
    auto geometry = load(fixture);
    require(!geometry.empty(), "empty external corpus");
    auto envelope = *Aabb::fromTriangle(geometry.front());
    for (auto triangle : geometry)
        envelope = envelope.merged(*Aabb::fromTriangle(triangle));
    envelope = bounds(envelope.minimum() - Vec3{2, 2, 2}, envelope.maximum() + Vec3{2, 2, 2});
    // Composition chooses a local origin from the supplied geometry on every
    // corpus. Absolute coordinates need not fit float's requested input error.
    const GroundFrame coordinates(envelope.center(), GroundUpAxis::positiveY);
    const auto localEnvelope =
        bounds(*coordinates.toLocal(envelope.minimum()), *coordinates.toLocal(envelope.maximum()));
    auto result = build(geometry, resource, settings(), coordinates, localEnvelope);
    if (result.status != GroundBuildStatus::built)
        std::fprintf(stderr,
                     "external-refusal status=%d work=%llu temporary-peak=%zu\n",
                     static_cast<int>(result.status),
                     static_cast<unsigned long long>(result.statistics.work),
                     result.statistics.peakTemporaryBytes);
    require(result.status == GroundBuildStatus::built && result.mesh, "external Ground build");
    topology(*result.mesh);
    const auto& mesh = *result.mesh;
    // Inspect components rather than assuming polygon zero belongs to the main
    // surface. This selects a nontrivial corpus journey from generated data.
    std::vector<bool> seen(mesh.polygons().size());
    std::uint32_t start{};
    std::size_t largest{};
    for (std::uint32_t root = 0; root < seen.size(); ++root) {
        if (seen[root])
            continue;
        std::vector<std::uint32_t> pending{root};
        seen[root] = true;
        std::size_t size{};
        while (!pending.empty()) {
            const auto state = pending.back();
            pending.pop_back();
            ++size;
            const auto polygon = mesh.polygons()[state];
            for (auto corner : mesh.corners().subspan(polygon.firstCorner, polygon.cornerCount))
                if (corner.neighbor && !seen[*corner.neighbor]) {
                    seen[*corner.neighbor] = true;
                    pending.push_back(*corner.neighbor);
                }
        }
        if (size > largest) {
            largest = size;
            start = root;
        }
    }
    // Independent Dijkstra oracle on the actual generated topology. The test
    // chooses a reachable nontrivial pair, never production fixture identities.
    std::vector<double> distance(mesh.polygons().size(), std::numeric_limits<double>::infinity());
    using Entry = std::pair<double, std::uint32_t>;
    std::priority_queue<Entry, std::vector<Entry>, std::greater<Entry>> queue;
    distance[start] = 0;
    queue.push({0, start});
    while (!queue.empty()) {
        auto [cost, state] = queue.top();
        queue.pop();
        if (cost != distance[state])
            continue;
        const auto polygon = mesh.polygons()[state];
        for (auto corner : mesh.corners().subspan(polygon.firstCorner, polygon.cornerCount))
            if (corner.neighbor) {
                const auto next = *corner.neighbor;
                const auto candidate =
                    cost + (mesh.polygons()[next].center - polygon.center).length();
                if (candidate < distance[next]) {
                    distance[next] = candidate;
                    queue.push({candidate, next});
                }
            }
    }
    std::uint32_t goal = start;
    for (std::uint32_t index = 0; index < distance.size(); ++index)
        if (std::isfinite(distance[index]) && distance[index] > distance[goal])
            goal = index;
    require(goal != start, "external pair trivial");
    auto [forward, path] = route(mesh, start, goal);
    auto [reverse, back] = route(mesh, goal, start);
    require(forward.status == SearchStatus::found && reverse.status == SearchStatus::found
                && path.size() > 2 && std::abs(forward.cost - distance[goal]) < 1e-9
                && std::abs(reverse.cost - forward.cost) < 1e-9,
            "external A*/Dijkstra mismatch");
    GroundSearchSpace invalid(mesh, static_cast<std::uint32_t>(mesh.polygons().size()), {17, 99});
    WorkBudget grant(100);
    WorkContext context{grant, *std::pmr::new_delete_resource()};
    require(invalid.evaluate({0}, context).status == SearchSourceStatus::invalid,
            "invalid goal admitted");
    std::printf(
        "external-probe triangles=%zu polygons=%zu steps=%zu distance=%.17g temporary-peak=%zu retained=%zu work=%llu\n",
        geometry.size(),
        mesh.polygons().size(),
        path.size(),
        forward.cost,
        result.statistics.peakTemporaryBytes,
        result.statistics.retainedBytes,
        static_cast<unsigned long long>(result.statistics.work));
    if (!output) {
        // Geometry edit derived from the corpus envelope, not production fixture
        // exceptions. Rebuild under a fresh revision; the original stays usable.
        const auto center = envelope.center().x;
        const auto width = (envelope.maximum().x - envelope.minimum().x) * .1;
        auto edited = geometry;
        std::erase_if(edited, [&](const Triangle& triangle) {
            const auto x = (triangle.a.x + triangle.b.x + triangle.c.x) / 3;
            return std::abs(x - center) < width;
        });
        require(!edited.empty() && edited.size() < geometry.size(), "external edit fixture");
        auto changed = build(edited, resource, settings(), coordinates, localEnvelope, {17, 2});
        require(changed.mesh && changed.mesh->revision() == SourceRevision{17, 2}
                    && mesh.revision() == SourceRevision{17, 1},
                "external revision/edit ownership");
        topology(*changed.mesh);
        require(route(mesh, start, goal).first.status == SearchStatus::found,
                "rebuild mutated old candidate");
    }
    if (output) {
        std::ofstream out(output);
        require(out.good(), "explicit test output unavailable");
        out.precision(17);
        for (auto polygon : mesh.polygons()) {
            out << "polygon";
            for (auto corner : mesh.corners().subspan(polygon.firstCorner, polygon.cornerCount)) {
                auto vertex = mesh.vertices()[corner.vertex];
                out << ' ' << vertex.x << ' ' << vertex.y << ' ' << vertex.z;
            }
            out << '\n';
        }
        for (auto step : path) {
            auto p = mesh.polygons()[step.state.value].center;
            out << "route " << p.x << ' ' << p.y << ' ' << p.z << '\n';
        }
        out.flush();
        require(out.good(), "explicit test output disk failure");
    }
}
} // namespace
int main(int argc, char** argv) {
    if (argc < 2)
        return 2;
    try {
        const std::string mode = argv[1];
        if (mode == "generation")
            generation();
        else if (mode == "parameters")
            parameters();
        else if (mode == "precision")
            precision();
        else if (mode == "resources")
            resources();
        else if (mode == "consumption" && (argc == 3 || argc == 4))
            consumption(argv[2], argc == 4 ? argv[3] : nullptr);
        else if (mode == "profile" && argc == 4) {
            const auto repetitions = std::stoul(argv[3]);
            require(repetitions > 0, "explicit profile repetitions required");
            for (unsigned long index = 0; index < repetitions; ++index)
                consumption(argv[2], nullptr);
        } else
            return 2;
        std::printf("PASS ground %s\n", argv[1]);
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "%s\n", error.what());
        return 1;
    }
}
