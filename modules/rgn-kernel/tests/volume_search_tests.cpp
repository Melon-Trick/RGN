// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/planning/volume_search.h>
#include <rgn/planning/search_registry.h>
#include "support/tracking_resource.h"
#include "support/cost_oracle.h"
#include "support/volume_scene.h"
#include <algorithm>
#include <array>
#include <cfenv>
#include <cmath>
#include <cstdio>
#include <charconv>
#include <limits>
#include <set>
#include <stdexcept>
#include <string_view>
#include <vector>

namespace {
using namespace rgn;
using rgn_tests::box;
using Boxes = rgn_tests::BoxVolumeGeometry;
using Memory = rgn_tests::TrackingResource;
constexpr std::uint64_t credits = 100000000;
constexpr std::size_t scratchBytes = 1 << 20;
constexpr SearchLimits limits{1 << 16, 1 << 18, 1 << 26};
void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
Aabb domain() {
    return box({0, 0, 0}, {16, 16, 16});
}
VolumeBuildResult
build(Boxes& geometry, Memory& memory, std::uint32_t depth = 4, Vec3 origin = {}) {
    WorkBudget work(credits);
    SparseVolumeBuilder builder;
    auto result = builder.build(geometry,
                                {domain(), origin, {20, depth + 1}},
                                VolumeSettings(depth),
                                {scratchBytes, 1 << 22, 1 << 20},
                                work,
                                memory);
    require(result.status == VolumeStatus::ready && result.volume, "search fixture volume build");
    return result;
}
struct Cells final : VolumeCellSink {
    std::vector<VolumeCell> values;
    bool offer(const VolumeCell& cell) override {
        if (cell.region == VolumeRegion::free)
            values.push_back(cell);
        return true;
    }
};
std::vector<VolumeCell> freeCells(const Volume& volume) {
    WorkBudget work(credits);
    WorkContext context{work, *std::pmr::new_delete_resource()};
    Cells sink;
    require(volume.visit(volume.bounds(), sink, scratchBytes, context).status
                == VolumeStatus::ready,
            "oracle cell enumeration");
    return sink.values;
}
bool neighbors(const Aabb& a, const Aabb& b) {
    const auto low = Vec3{std::max(a.minimum().x, b.minimum().x),
                          std::max(a.minimum().y, b.minimum().y),
                          std::max(a.minimum().z, b.minimum().z)};
    const auto high = Vec3{std::min(a.maximum().x, b.maximum().x),
                           std::min(a.maximum().y, b.maximum().y),
                           std::min(a.maximum().z, b.maximum().z)};
    if (low.x > high.x || low.y > high.y || low.z > high.z)
        return false;
    return unsigned(low.x == high.x) + unsigned(low.y == high.y) + unsigned(low.z == high.z) == 1;
}
// Independent dense, linear-scan Dijkstra over an explicitly enumerated fixture
// graph. Intentionally NOT the runtime tree visitor/heap/neighbor algorithm.
double reference(const Volume& volume, Vec3 start, Vec3 goal) {
    const auto cells = freeCells(volume);
    WorkBudget work(credits);
    WorkContext context{work, *std::pmr::new_delete_resource()};
    const auto first = volume.locate(start, context).cell->id,
               last = volume.locate(goal, context).cell->id;
    if (first == last)
        return (goal - start).length();
    const auto index = [&](VolumeCellId id) {
        return std::find_if(
                   cells.begin(), cells.end(), [&](const auto& cell) { return cell.id == id; })
               - cells.begin();
    };
    std::vector<double> distance(cells.size(), std::numeric_limits<double>::infinity());
    std::vector<bool> seen(cells.size());
    distance[index(first)] = (cells[index(first)].bounds.center() - start).length();
    for (std::size_t step = 0; step < cells.size(); ++step) {
        std::size_t current = cells.size();
        for (std::size_t i = 0; i < cells.size(); ++i)
            if (!seen[i] && (current == cells.size() || distance[i] < distance[current]))
                current = i;
        if (current == cells.size() || !std::isfinite(distance[current]))
            break;
        seen[current] = true;
        if (cells[current].id == last)
            return distance[current] + (goal - cells[current].bounds.center()).length();
        for (std::size_t i = 0; i < cells.size(); ++i)
            if (neighbors(cells[current].bounds, cells[i].bounds))
                distance[i] = std::min(
                    distance[i],
                    distance[current]
                        + (cells[i].bounds.center() - cells[current].bounds.center()).length());
    }
    return std::numeric_limits<double>::infinity();
}
std::unique_ptr<SearchQuery>
query(SearchSpace& source, WorkBudget& work, Memory& memory, SearchLimits caps = limits) {
    SearchRegistry registry;
    auto created = registry.create(searchAlgorithms::aStar, source, {0}, work, caps, memory);
    require(created.status == SearchCreationStatus::ready && created.query, "shared A* creation");
    return std::move(created.query);
}
SearchReport finish(SearchQuery& query, std::uint64_t slice = 7) {
    SearchReport report;
    do {
        report = query.advance(slice);
    } while (report.status == SearchStatus::inProgress);
    return report;
}
struct Route {
    SearchReport report;
    std::vector<Vec3> points;
};
Route route(VolumeSearchSpace& source, WorkBudget& work, Memory& memory, std::uint64_t slice = 7) {
    auto search = query(source, work, memory);
    Route result{finish(*search, slice), {}};
    if (result.report.status != SearchStatus::found)
        return result;
    std::vector<SearchPathStep> path(result.report.pathSize);
    require(search->copyPath(path) == SearchCopyStatus::copied, "whole graph path copy");
    WorkContext context{work, memory};
    rgn_tests::CostOracle cost(0);
    for (std::size_t i = 0; i < path.size(); ++i) {
        const auto point = source.position(path[i].state, context);
        require(point.status == SearchSourceStatus::ready && point.position, "path state position");
        if (i) {
            require(path[i].action == SearchAction{path[i].state.value},
                    "action enters its target state");
            cost = cost + rgn_tests::CostOracle((*point.position - result.points.back()).length());
        }
        require(path[i].cost == cost.rounded(),
                "prefix rounds the independent exact sum of anchor/center edge costs once");
        result.points.push_back(*point.position);
    }
    require(path.front().state == VolumeSearchSpace::initialState()
                && cost.rounded() == result.report.cost,
            "complete path cost/start");
    return result;
}
// Continuous segment/AABB slab oracle for POINT geometry only. It deliberately
// does not claim finite-body flight or duplicate a native trajectory validator.
bool collision(Vec3 from, Vec3 to, const Aabb& obstacle) {
    const std::array a{from.x, from.y, from.z}, b{to.x, to.y, to.z},
        low{obstacle.minimum().x, obstacle.minimum().y, obstacle.minimum().z},
        high{obstacle.maximum().x, obstacle.maximum().y, obstacle.maximum().z};
    double enter = 0, leave = 1;
    for (unsigned axis = 0; axis < 3; ++axis) {
        const auto delta = b[axis] - a[axis];
        if (delta == 0) {
            if (a[axis] < low[axis] || a[axis] > high[axis])
                return false;
            continue;
        }
        const auto first = (low[axis] - a[axis]) / delta, last = (high[axis] - a[axis]) / delta;
        enter = std::max(enter, std::min(first, last));
        leave = std::min(leave, std::max(first, last));
        if (enter > leave)
            return false;
    }
    return true;
}
void routes() {
    for (bool vertical : {false, true})
        for (bool reverse : {false, true}) {
            Boxes geometry;
            geometry.solids.push_back(vertical ? box({6, 0, 0}, {10, 12, 16})
                                               : box({6, 0, 0}, {10, 16, 12}));
            Memory memory;
            auto volume = build(geometry, memory, 4, {1e12, -1e12, 1e12});
            const Vec3 start = reverse ? Vec3{15, 8, 8} : Vec3{1, 8, 8},
                       goal = reverse ? Vec3{1, 8, 8} : Vec3{15, 8, 8};
            VolumeSearchSpace source(*volume.volume, start, goal, scratchBytes, {30, 1});
            WorkBudget work(credits);
            const auto result = route(source, work, memory, reverse ? 1 : 7);
            require(result.report.status == SearchStatus::found && result.points.front() == start
                        && result.points.back() == goal,
                    "exact anchors on translated horizontal/vertical detours");
            require(std::any_of(result.points.begin(),
                                result.points.end(),
                                [&](Vec3 point) { return (vertical ? point.y : point.z) > 12; }),
                    "detour actually uses the available 3D dimension");
            for (std::size_t i = 1; i < result.points.size(); ++i)
                for (const auto& obstacle : geometry.solids)
                    require(!collision(result.points[i - 1], result.points[i], obstacle),
                            "point polyline avoids actual fixture solids continuously");
            const auto optimum = reference(*volume.volume, start, goal);
            require(std::abs(result.report.cost - optimum) <= 1e-10,
                    "independent discrete-graph optimum");
            std::printf(
                "volume route vertical=%d reverse=%d path=%zu cost=%.17g work=%llu peak=%zu\n",
                vertical,
                reverse,
                result.points.size(),
                result.report.cost,
                static_cast<unsigned long long>(result.report.statistics.work),
                result.report.statistics.peakBytes);
        }
    Boxes geometry;
    geometry.solids.push_back(box({6, 6, 6}, {10, 10, 10}));
    Memory memory;
    auto volume = build(geometry, memory);
    const auto cells = freeCells(*volume.volume);
    VolumeSearchSpace source(*volume.volume, {1, 1, 1}, {15, 15, 15}, scratchBytes, {31, 1});
    WorkBudget work(credits);
    WorkContext context{work, memory};
    bool unequal = false;
    for (const auto& from : cells) {
        struct Collect final : SearchTransitionSink {
            std::vector<SearchTransition> edges;
            bool offer(const SearchTransition& edge) override {
                edges.push_back(edge);
                return true;
            }
        } out;
        require(source.expand({static_cast<std::uint64_t>(from.id.value) + 2}, out, context)
                    == SearchSourceStatus::ready,
                "adaptive neighbor enumeration");
        std::set<std::uint64_t> actual, expected;
        for (const auto& edge : out.edges)
            if (edge.target.value >= 2)
                require(actual.insert(edge.target.value).second, "no duplicate face neighbor");
        for (const auto& to : cells)
            if (neighbors(from.bounds, to.bounds)) {
                expected.insert(static_cast<std::uint64_t>(to.id.value) + 2);
                unequal = unequal
                          || (from.bounds.maximum().x - from.bounds.minimum().x
                              != to.bounds.maximum().x - to.bounds.minimum().x);
            }
        require(actual == expected,
                "pruned faces equal independent all-pairs adjacency, excluding edge/corner links");
    }
    require(unequal, "fixture really covers unequal adjacent cell sizes");
}
// Alternate provider with an opaque, non-contiguous cell id. Diagnostic counts
// are NOT an ID range. No concrete SparseVolume/descriptor assumptions allowed.
struct OpaqueVolume final : Volume {
    VolumeBuildStatistics stats;
    const VolumeCellId identity{std::numeric_limits<std::uint32_t>::max()};
    OpaqueVolume() {
        stats.cells = 1;
        stats.leaves = stats.freeLeaves = 1;
    }
    SourceRevision revision() const noexcept override {
        return {70, 1};
    }
    Aabb bounds() const noexcept override {
        return domain();
    }
    Vec3 origin() const noexcept override {
        return {};
    }
    VolumeSettings settings() const noexcept override {
        return VolumeSettings(0);
    }
    bool fullyKnown() const noexcept override {
        return true;
    }
    const VolumeBuildStatistics& statistics() const noexcept override {
        return stats;
    }
    VolumeCellResult cell(VolumeCellId id, std::size_t, WorkContext& context) const override {
        if (!context.work.consume(1))
            return {VolumeStatus::workLimit, {}, {}};
        if (id != identity)
            return {VolumeStatus::invalidInput, {}, {}};
        return {
            VolumeStatus::ready, VolumeCell{identity, bounds(), VolumeRegion::free, 0, true}, {}};
    }
    VolumeCellResult locate(Vec3 point, WorkContext& context) const override {
        if (bounds().classify(point) != PointRelation::inside)
            return {VolumeStatus::outside, {}, {}};
        return cell(identity, 0, context);
    }
    VolumeVisitResult
    visit(const Aabb&, VolumeCellSink& sink, std::size_t, WorkContext& context) const override {
        const auto c = cell(identity, 0, context);
        return {c.status == VolumeStatus::ready
                    ? (sink.offer(*c.cell) ? VolumeStatus::ready : VolumeStatus::stopped)
                    : c.status,
                {}};
    }
    VolumeRegionResult classify(const Aabb&, std::size_t, WorkContext&) const override {
        return {{VolumeStatus::ready, VolumeRegion::free}, {}};
    }
};
void anchors() {
    Boxes geometry;
    Memory memory;
    auto volume = build(geometry, memory);
    const Vec3 start{.125, .5, .75}, goal{15.75, 2.25, 3.125};
    VolumeSearchSpace source(*volume.volume, start, goal, 0, {32, 1});
    WorkBudget work(credits);
    const auto result = route(source, work, memory);
    require(result.report.status == SearchStatus::found
                && result.points == std::vector<Vec3>{start, goal}
                && result.report.cost == (goal - start).length(),
            "same free leaf links exact anchors directly, not a center snap");
    VolumeSearchSpace identical(*volume.volume, start, start, 0, {32, 2});
    WorkBudget same(credits);
    const auto zero = route(identical, same, memory);
    require(zero.report.status == SearchStatus::found && zero.points == std::vector<Vec3>{start}
                && zero.report.cost == 0,
            "same exact position is already the geometric goal");
    OpaqueVolume alternative;
    VolumeSearchSpace opaque(alternative, start, goal, 0, {32, 3});
    WorkBudget other(credits);
    const auto opaqueRoute = route(opaque, other, memory);
    require(opaqueRoute.points == result.points && opaqueRoute.report.cost == result.report.cost,
            "substitutable opaque-id volume");
    WorkContext context{other, memory};
    const auto center =
        opaque.position({static_cast<std::uint64_t>(alternative.identity.value) + 2}, context);
    require(center.status == SearchSourceStatus::ready
                && center.position == alternative.bounds().center(),
            "largest opaque cell ID maps without pair-code overflow");
}
void availability() {
    for (bool missing : {false, true}) {
        Boxes geometry;
        const auto wall = box({7, 0, 0}, {9, 16, 16});
        (missing ? geometry.missing : geometry.solids).push_back(wall);
        Memory memory;
        auto volume = build(geometry, memory);
        VolumeSearchSpace source(*volume.volume, {2, 8, 8}, {14, 8, 8}, scratchBytes, {33, 1});
        WorkBudget work(credits);
        const auto result = route(source, work, memory);
        require(result.report.status == (missing ? SearchStatus::missingData : SearchStatus::noPath)
                    && result.report.pathSize == 0,
                "exhausted known graph distinguishes missing data from closed discrete noPath");
    }
    Boxes partial;
    partial.missing.push_back(box({0, 0, 12}, {16, 16, 16}));
    Memory memory;
    auto volume = build(partial, memory);
    VolumeSearchSpace known(*volume.volume, {1, 1, 1}, {15, 1, 1}, scratchBytes, {33, 2});
    WorkBudget knownWork(credits);
    const auto found = route(known, knownWork, memory);
    require(!volume.volume->fullyKnown() && found.report.status == SearchStatus::found,
            "unknown elsewhere cannot abort an available known route");
    VolumeSearchSpace absentGoal(*volume.volume, {1, 1, 1}, {1, 1, 14}, scratchBytes, {33, 3});
    WorkBudget absentWork(credits);
    require(route(absentGoal, absentWork, memory).report.status == SearchStatus::missingData,
            "unknown endpoint is not a known valid goal");
    Boxes slit;
    slit.solids = {box({6, 0, 0}, {10, 7, 16}), box({6, 9, 0}, {10, 16, 16})};
    for (const auto depth : {4U, 5U}) {
        auto candidate = build(slit, memory, depth);
        VolumeSearchSpace narrow(
            *candidate.volume, {2, 8, 8}, {14, 8, 8}, scratchBytes, {34, depth});
        WorkBudget work(credits);
        const auto result = route(narrow, work, memory);
        require(result.report.status == (depth == 4 ? SearchStatus::noPath : SearchStatus::found),
                "resolution change is explicit, not hidden retries or physical impossibility");
        if (depth == 5) {
            WorkContext context{work, memory};
            const auto body = candidate.volume->classify(
                box({7.75, 6.75, 7.75}, {8.25, 9.25, 8.25}), scratchBytes, context);
            require(body.check.status == VolumeStatus::ready
                        && body.check.region != VolumeRegion::free,
                    "point topology does not certify an oversized body through the slit");
        }
    }
}
struct View final : Volume {
    const Volume& base;
    SourceRevision version;
    std::function<void(WorkContext&)> onLocate, onCell, onVisit;
    bool emptyLocate{}, wrongId{};
    explicit View(const Volume& base) : base(base), version(base.revision()) {}
    SourceRevision revision() const noexcept override {
        return version;
    }
    Aabb bounds() const noexcept override {
        return base.bounds();
    }
    Vec3 origin() const noexcept override {
        return base.origin();
    }
    VolumeSettings settings() const noexcept override {
        return base.settings();
    }
    bool fullyKnown() const noexcept override {
        return base.fullyKnown();
    }
    const VolumeBuildStatistics& statistics() const noexcept override {
        return base.statistics();
    }
    VolumeCellResult locate(Vec3 point, WorkContext& context) const override {
        if (onLocate)
            onLocate(context);
        auto result = base.locate(point, context);
        if (emptyLocate)
            result.cell.reset();
        return result;
    }
    VolumeCellResult cell(VolumeCellId id, std::size_t bytes, WorkContext& context) const override {
        if (onCell)
            onCell(context);
        auto result = base.cell(id, bytes, context);
        if (wrongId && result.cell)
            result.cell->id.value ^= 1;
        return result;
    }
    VolumeVisitResult visit(const Aabb& region,
                            VolumeCellSink& sink,
                            std::size_t bytes,
                            WorkContext& context) const override {
        if (onVisit)
            onVisit(context);
        return base.visit(region, sink, bytes, context);
    }
    VolumeRegionResult
    classify(const Aabb& region, std::size_t bytes, WorkContext& context) const override {
        return base.classify(region, bytes, context);
    }
};
void portIndex() {
    OpaqueVolume volume;
    View view(volume);
    Memory retained, scratch;
    const std::array<Vec3, 4> points{{{1, 2, 2}, {3, 4, 5}, {1, 2, 2}, {16, 8, 8}}};
    constexpr auto revision = SourceRevision{72, 1};
    const auto space = [&] {
        return VolumeSearchSpace(view, VolumeSearchPorts{points, {3}}, scratchBytes, revision);
    };
    WorkBudget work(credits);
    WorkContext context{work, scratch};
    auto indexed = space();
    WorkBudget shortGrant(points.size() + 2);
    WorkContext limited{shortGrant, scratch};
    require(indexed.indexPorts(retained, limited) == SearchSourceStatus::workLimit
                && shortGrant.exhausted() && retained.live == 0,
            "an interrupted index releases its partially prepared storage");
    view.wrongId = true;
    require(indexed.indexPorts(retained, context) == SearchSourceStatus::invalid
                && retained.live == 0,
            "a malformed canonical cell cannot publish a partial index");
    view.wrongId = false;
    retained.refuse = true;
    require(indexed.indexPorts(retained, context) == SearchSourceStatus::allocationFailure
                && retained.live == 0,
            "allocation failure leaves the borrowed topology intact");
    retained.refuse = false;
    view.onCell = [&](WorkContext&) { ++view.version.revision; };
    auto stale = space();
    require(stale.indexPorts(retained, context) == SearchSourceStatus::stale && retained.live == 0,
            "revision change during indexing publishes no retention");
    view.onCell = {};

    auto published = space();
    require(published.indexPorts(retained, context) == SearchSourceStatus::ready
                && retained.live > 0 && scratch.live == 0,
            "index retention and provider scratch have distinct owners");
    const auto allocations = retained.allocations;
    auto copied = published;
    view.onLocate = [](WorkContext&) { throw std::runtime_error("unneeded anchor lookup"); };
    const auto point = copied.position({2}, context);
    require(point.status == SearchSourceStatus::ready && point.position == points[2]
                && copied.presence({3}, context).present && retained.allocations == allocations,
            "an immutable anchor proof survives copy and does not query or allocate again");
    ++view.version.revision;
    require(copied.position({2}, context).status == SearchSourceStatus::stale,
            "an indexed exact point cannot outlive its volume revision");
}
void validity() {
    Boxes geometry;
    geometry.solids.push_back(box({6, 6, 6}, {10, 10, 10}));
    Memory memory;
    auto volume = build(geometry, memory);
    View view(*volume.volume);
    const auto expect = [&](SearchStatus status) {
        VolumeSearchSpace source(view, {1, 1, 1}, {15, 15, 15}, scratchBytes, {35, 1});
        WorkBudget work(credits);
        require(route(source, work, memory).report.status == status,
                "typed substituted-volume refusal");
    };
    view.emptyLocate = true;
    expect(SearchStatus::invalidSource);
    view.emptyLocate = false;
    view.wrongId = true;
    expect(SearchStatus::invalidSource);
    view.wrongId = false;
    view.onVisit = [](WorkContext&) { throw std::runtime_error("view failure"); };
    expect(SearchStatus::callbackFailure);
    view.onVisit = {};
    view.onCell = [](WorkContext&) { throw std::bad_alloc(); };
    expect(SearchStatus::allocationFailure);
    view.onCell = {};
    view.onCell = [&](WorkContext&) { ++view.version.revision; };
    expect(SearchStatus::stale);
    view.onCell = {};
    WorkBudget work(credits);
    WorkContext context{work, memory};
    VolumeSearchSpace cached(view, {1, 1, 1}, {15, 15, 15}, scratchBytes, {35, 2});
    require(cached.position({0}, context).status == SearchSourceStatus::ready,
            "anchor proof cached under a coherent view");
    const auto rounding = std::fegetround();
    require(std::fesetround(FE_DOWNWARD) == 0, "rounding fixture");
    const auto changed = cached.position({0}, context);
    std::fesetround(rounding);
    require(changed.status == SearchSourceStatus::numericRange && !changed.position,
            "cached anchors do not bypass numerical guard");
    auto pending = query(cached, work, memory);
    ++view.version.revision;
    require(finish(*pending).status == SearchStatus::stale,
            "source revision exposes changed volume before advance");
    VolumeSearchSpace invalid(view,
                              {std::numeric_limits<double>::quiet_NaN(), 1, 1},
                              {15, 15, 15},
                              scratchBytes,
                              {35, 3});
    WorkBudget invalidWork(credits);
    require(route(invalid, invalidWork, memory).report.status == SearchStatus::invalidSource,
            "nonfinite exact anchor refuses");
    VolumeSearchSpace blocked(view, {8, 8, 8}, {15, 15, 15}, scratchBytes, {35, 4});
    WorkBudget blockedWork(credits);
    require(route(blocked, blockedWork, memory).report.status == SearchStatus::invalidSource,
            "occupied endpoint is not a traversable graph state");
    VolumeSearchSpace cancelled(view, {1, 1, 1}, {15, 15, 15}, scratchBytes, {35, 5});
    WorkBudget cancelWork(credits);
    auto cancel = query(cancelled, cancelWork, memory);
    require(cancel->advance(1).status == SearchStatus::inProgress,
            "cancellation fixture really pending");
    const auto used = cancelWork.used();
    cancel->cancel();
    require(cancel->advance(100).status == SearchStatus::cancelled && cancelWork.used() == used,
            "cancelled geometric query never advances/refunds work");
    VolumeSearchSpace completed(view, {1, 1, 1}, {2, 1, 1}, scratchBytes, {35, 6});
    WorkBudget completedWork(credits);
    auto finished = query(completed, completedWork, memory);
    require(finish(*finished).status == SearchStatus::found, "copy invalidation fixture found");
    ++view.version.revision;
    std::array<SearchPathStep, 2> output{{{{999}, {}, -1}, {{999}, {}, -1}}};
    require(finished->copyPath(output) == SearchCopyStatus::stale
                && output.front().state.value == 999,
            "changed volume prevents stale path publication");
    Boxes empty;
    SparseVolumeBuilder builder;
    WorkBudget wideWork(credits);
    const auto extreme = std::numeric_limits<double>::max();
    auto wide = builder.build(empty,
                              {box({-extreme, -1, -1}, {extreme, 1, 1}), {}, {37, 1}},
                              VolumeSettings(0),
                              {0, 0, 1},
                              wideWork,
                              memory);
    VolumeSearchSpace overflow(*wide.volume, {-extreme, 0, 0}, {extreme, 0, 0}, 0, {37, 2});
    require(route(overflow, wideWork, memory).report.status == SearchStatus::numericRange,
            "nonrepresentable geometric cost refuses, never zero/clamped/found");
}
void resources() {
    Boxes geometry;
    geometry.solids.push_back(box({6, 6, 6}, {10, 10, 10}));
    Memory memory;
    auto volume = build(geometry, memory);
    const auto worldBytes = memory.live;
    VolumeSearchSpace source(*volume.volume, {1, 8, 8}, {15, 8, 8}, scratchBytes, {36, 1});
    WorkBudget work(credits);
    auto baseline = query(source, work, memory);
    const auto report = finish(*baseline);
    require(report.status == SearchStatus::found
                && memory.live == worldBytes + report.statistics.residentBytes,
            "workspace separate from shared volume, scratch released");
    baseline.reset();
    require(memory.live == worldBytes, "query destruction retains only the shared map");
    VolumeSearchSpace bounded(*volume.volume, {1, 8, 8}, {15, 8, 8}, scratchBytes, {36, 1});
    WorkBudget oneLess(report.statistics.work - 1);
    auto limited = query(bounded, oneLess, memory);
    require(finish(*limited).status == SearchStatus::workLimit,
            "one credit below complete geometric route, no new grant");
    limited.reset();
    VolumeSearchSpace noScratch(*volume.volume, {1, 8, 8}, {15, 8, 8}, 0, {36, 1});
    WorkBudget scratchWork(credits);
    require(route(noScratch, scratchWork, memory).report.status == SearchStatus::memoryLimit,
            "source traversal scratch limit propagates through common A*");
    VolumeSearchSpace capped(*volume.volume, {1, 8, 8}, {15, 8, 8}, scratchBytes, {36, 1});
    WorkBudget capWork(credits);
    auto capacity = query(capped, capWork, memory, {1, 8, 1 << 20});
    require(finish(*capacity).status == SearchStatus::stateLimit,
            "outer state quota still authoritative");
    capacity.reset();
    VolumeSearchSpace byteLimited(*volume.volume, {1, 8, 8}, {15, 8, 8}, scratchBytes, {36, 1});
    WorkBudget byteWork(credits);
    auto byteCap =
        query(byteLimited,
              byteWork,
              memory,
              {limits.maximumStates, limits.maximumQueuedEntries, report.statistics.peakBytes - 1});
    require(finish(*byteCap).status == SearchStatus::memoryLimit,
            "outer query bytes include nested source traversal/sink allocations");
    byteCap.reset();
    WorkBudget direct(credits);
    WorkContext context{direct, memory};
    VolumeSearchSpace allocation(*volume.volume, {1, 8, 8}, {15, 8, 8}, scratchBytes, {36, 1});
    const auto leaf = *volume.volume->locate({1, 8, 8}, context).cell;
    const SearchState node{static_cast<std::uint64_t>(leaf.id.value) + 2};
    require(allocation.position({0}, context).status == SearchSourceStatus::ready,
            "allocation fixture prepares anchors");
    struct Stop final : SearchTransitionSink {
        unsigned calls{};
        bool offer(const SearchTransition&) override {
            ++calls;
            return false;
        }
    } stop;
    memory.refuse = true;
    const auto fixed = allocation.position(node, context);
    const auto failed = allocation.expand(node, stop, context);
    memory.refuse = false;
    require(fixed.status == SearchSourceStatus::ready && fixed.position == leaf.bounds.center(),
            "shallow cell position needs no upstream scratch allocation");
    require(failed == SearchSourceStatus::allocationFailure && stop.calls == 0
                && memory.live == worldBytes,
            "refused traversal scratch publishes no partial edges");
    require(allocation.expand(node, stop, context) == SearchSourceStatus::invalid
                && stop.calls == 1,
            "stop sink prevents falsely complete enumeration");
    std::printf(
        "volume search world=%zu source-control=%zu query-peak=%zu states=%zu generated=%llu work=%llu\n",
        worldBytes,
        sizeof(VolumeSearchSpace),
        report.statistics.peakBytes,
        report.statistics.states,
        static_cast<unsigned long long>(report.statistics.generated),
        static_cast<unsigned long long>(report.statistics.work));
}
void profile(unsigned repetitions) {
    require(repetitions > 0, "positive graph profile repetitions");
    std::array<Boxes, 3> geometry;
    geometry[0].solids = {box({6, 0, 0}, {10, 12, 16})};
    geometry[1].solids = {box({6, 0, 0}, {10, 16, 12})};
    geometry[2].solids = {box({6, 0, 0}, {10, 7, 16}), box({6, 9, 0}, {10, 16, 16})};
    std::array<Memory, 3> worldMemory;
    std::array<VolumeBuildResult, 3> volumes;
    std::size_t worldBytes{}, queryPeak{}, states{}, pathSteps{};
    std::uint64_t buildWork{}, queryWork{}, expansions{}, generated{};
    double costs{};
    for (unsigned scene = 0; scene < 3; ++scene) {
        volumes[scene] = build(geometry[scene], worldMemory[scene], scene == 2 ? 5 : 4);
        worldBytes += worldMemory[scene].live;
        buildWork += volumes[scene].statistics.work;
    }
    for (unsigned repeat = 0; repeat < repetitions; ++repeat)
        for (unsigned scene = 0; scene < 3; ++scene) {
            const auto start = repeat % 2 ? Vec3{15, 8, 8} : Vec3{1, 8, 8},
                       goal = repeat % 2 ? Vec3{1, 8, 8} : Vec3{15, 8, 8};
            VolumeSearchSpace source(*volumes[scene].volume,
                                     start,
                                     goal,
                                     scratchBytes,
                                     {90, 1 + static_cast<std::uint64_t>(repeat) * 3 + scene});
            WorkBudget work(credits);
            Memory workspace;
            const auto result = route(source, work, workspace);
            require(result.report.status == SearchStatus::found && result.points.front() == start
                        && result.points.back() == goal,
                    "profile actual shared search/owned output, no retries or oracle work");
            require(workspace.live == 0, "profile query workspace released");
            queryWork += work.used();
            expansions += result.report.statistics.expansions;
            generated += result.report.statistics.generated;
            queryPeak = std::max(queryPeak, workspace.peak);
            states = std::max(states, result.report.statistics.states);
            pathSteps += result.points.size();
            costs += result.report.cost;
        }
    std::printf(
        "volume search profile repetitions=%u resident-worlds=3 world-bytes=%zu source-control=%zu query-peak=%zu max-states=%zu path-steps=%zu build-work=%llu query-work=%llu expansions=%llu generated=%llu costs=%.17g\n",
        repetitions,
        worldBytes,
        sizeof(VolumeSearchSpace),
        queryPeak,
        states,
        pathSteps,
        static_cast<unsigned long long>(buildWork),
        static_cast<unsigned long long>(queryWork),
        static_cast<unsigned long long>(expansions),
        static_cast<unsigned long long>(generated),
        costs);
}
} // namespace
int main(int argc, char** argv) {
    try {
        require(argc >= 2, "volume search category");
        const std::string_view category = argv[1];
        if (category == "profile") {
            require(argc == 3, "graph profile repetitions");
            unsigned count{};
            const std::string_view text = argv[2];
            const auto parsed = std::from_chars(text.data(), text.data() + text.size(), count);
            require(parsed.ec == std::errc{} && parsed.ptr == text.data() + text.size(),
                    "profile count syntax");
            profile(count);
            return 0;
        }
        require(argc == 2, "category takes no extra arguments");
        if (category == "routes")
            routes();
        else if (category == "anchors")
            anchors();
        else if (category == "availability")
            availability();
        else if (category == "validity")
            validity();
        else if (category == "resources")
            resources();
        else if (category == "port-index")
            portIndex();
        else
            throw std::runtime_error("unknown volume search category");
        std::printf("volume search %s: passed\n", argv[1]);
        return 0;
    } catch (const std::exception& e) {
        std::fprintf(stderr, "volume search: %s\n", e.what());
        return 1;
    }
}
