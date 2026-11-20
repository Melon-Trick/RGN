// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/planning/volume_movement.h>
#include <rgn/planning/search_registry.h>
#include <rgn/planning/volume_search.h>
#include <rgn/planning/joined_movement.h>
#include <rgn/planning/movement_graph.h>
#include <rgn/planning/incremental_search.h>
#include <rgn/movement/movement_builder.h>
#include "support/volume_scene.h"
#include "support/tracking_resource.h"
#include "simulation/box_world.h"
#include "simulation/movement_descriptions.h"
#include <array>
#include <chrono>
#include <algorithm>
#include <cstdio>
#include <deque>
#include <limits>
#include <map>
#include <tuple>
#include <set>
#include <string_view>
#include <vector>

namespace {
using namespace rgn;
using rgn_tests::box;
using Memory = rgn_tests::TrackingResource;
constexpr std::uint64_t credits = 100000000;
constexpr VolumeMovementLimits caps{1 << 20, 1 << 20, 1024};
void require(bool value, const char* text) {
    if (!value)
        throw std::runtime_error(text);
}
MovementState at(Vec3 point, Vec3 velocity = {}, std::uint64_t host = 0) {
    return {point, velocity, {}, host};
}
struct Host final : studio::simulation::BoxBodyWorld {
    Aabb domain = box({0, 0, 0}, {16, 16, 16});
    Host() : BoxBodyWorld({1}, {22, 1}, {0, -10, 0}, {.2, .2, .2}, false, -100, 24) {}
    MovementBodyCheck
    validate(const MovementCandidate& c, MovementTrajectory& path, WorkContext& context) override {
        const auto bounds = path.bounds(0, path.duration());
        if (bounds.status != MovementStatus::ready)
            return answer(bounds.status);
        const auto body = box(bounds.bounds->minimum() + shape.envelope().minimum(),
                              bounds.bounds->maximum() + shape.envelope().maximum());
        if (!rgn_tests::contains(domain, body))
            return answer(MovementStatus::refused, MovementRefusal::coverage);
        return validateBody(c, path, context);
    }
};
struct Scene {
    Memory memory;
    rgn_tests::BoxVolumeGeometry geometry;
    Host host;
    std::unique_ptr<Volume> volume;
    std::shared_ptr<const MovementModel> model =
        MovementBuilder(
            studio::simulation::demonstration::flying({100, 100, 100, 10}, {1, 0, 0}, 100))
            .build({23, 1})
            .model;
    std::array<double, 1> durations{2};
    std::array<VolumeMovementVariant, 1> variants{{{{}, 0}}};
    std::array<MovementChoice, 1> choices{{{model, 100, durations}}};
    void build(unsigned depth = 3) {
        WorkBudget work(credits);
        SparseVolumeBuilder builder;
        auto result = builder.build(geometry,
                                    {host.domain, {1e12, -1e12, 1e12}, {24, 1}},
                                    VolumeSettings(depth),
                                    {1 << 20, 1 << 22, 1 << 20},
                                    work,
                                    memory);
        require(result.status == VolumeStatus::ready && result.volume, "fixture volume");
        volume = std::move(result.volume);
        host.obstacles = geometry.solids;
        host.obstacles.insert(
            host.obstacles.end(), geometry.missing.begin(), geometry.missing.end());
    }
    VolumeMovementBuild source(WorkBudget& work,
                               VolumeMovementLimits limits = caps,
                               MovementState a = at({1, 8, 8}),
                               MovementState b = at({15, 8, 8})) {
        return buildVolumeMovementSource(
            *volume, a, b, variants, choices, {1}, limits, {25, 1}, work, memory);
    }
};
struct Collect final : MovementTransitionSink {
    std::vector<MovementTransition> values;
    bool offer(const MovementTransition& value) override {
        values.push_back(value);
        return true;
    }
};
// Alternate provider: opaque remapped IDs and deliberately varying visit order.
// Test adapter only; its collection is not part of production memory measures.
struct View final : Volume {
    const Volume& base;
    SourceRevision version;
    std::uint32_t mask;
    mutable bool reverse{};
    View(const Volume& base, std::uint32_t mask = 0)
        : base(base), version(base.revision()), mask(mask) {}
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
    VolumeCellResult mapped(VolumeCellResult result) const {
        if (result.cell)
            result.cell->id.value ^= mask;
        return result;
    }
    VolumeCellResult locate(Vec3 p, WorkContext& context) const override {
        return mapped(base.locate(p, context));
    }
    VolumeCellResult cell(VolumeCellId id, std::size_t bytes, WorkContext& context) const override {
        return mapped(base.cell({id.value ^ mask}, bytes, context));
    }
    VolumeVisitResult visit(const Aabb& bounds,
                            VolumeCellSink& sink,
                            std::size_t bytes,
                            WorkContext& context) const override {
        struct Buffer final : VolumeCellSink {
            std::vector<VolumeCell> cells;
            bool offer(const VolumeCell& c) override {
                cells.push_back(c);
                return true;
            }
        } buffer;
        auto result = base.visit(bounds, buffer, bytes, context);
        if (result.status != VolumeStatus::ready)
            return result;
        reverse = !reverse;
        if (reverse)
            std::reverse(buffer.cells.begin(), buffer.cells.end());
        for (auto c : buffer.cells) {
            c.id.value ^= mask;
            if (!sink.offer(c)) {
                result.status = VolumeStatus::stopped;
                break;
            }
        }
        return result;
    }
    VolumeRegionResult
    classify(const Aabb& region, std::size_t bytes, WorkContext& context) const override {
        return base.classify(region, bytes, context);
    }
};
struct Route {
    SearchReport report;
    std::vector<SearchPathStep> path;
    MovementSearchStatistics movements;
    std::size_t shortcutRequests{};
    std::size_t shortcutRefusals{};
};
struct MeasuredSpace final : SearchSpace, SearchShortcutSource {
    MovementSearchSpace& space;
    std::size_t requests{};
    std::size_t refusals{};
    explicit MeasuredSpace(MovementSearchSpace& space) : space(space) {}
    SourceRevision revision() const noexcept override {
        return space.revision();
    }
    SearchEvaluation evaluate(SearchState state, WorkContext& context) override {
        return space.evaluate(state, context);
    }
    SearchSourceStatus
    expand(SearchState state, SearchTransitionSink& sink, WorkContext& context) override {
        return space.expand(state, sink, context);
    }
    SearchSourceStatus exhaustionStatus() const noexcept override {
        return space.exhaustionStatus();
    }
    bool supportsShortcuts() const noexcept override {
        return space.supportsShortcuts();
    }
    SearchShortcutLookup
    shortcut(SearchState from, SearchState target, WorkContext& context) override {
        ++requests;
        const auto before = space.statistics().refused;
        auto result = space.shortcut(from, target, context);
        if (!result.transition && space.statistics().refused > before)
            ++refusals;
        return result;
    }
};
Route solve(VolumeMovementBuild& source,
            Host& host,
            WorkBudget& work,
            Memory& memory,
            std::uint64_t slice = 7,
            std::string_view strategy = searchAlgorithms::aStar) {
    require(source.status == SearchSourceStatus::ready && source.source, "source publication");
    MovementSearchSpace space(
        *source.source, host, source.goalState, {1 << 20, 1e-7, 1e-7}, {26, 1});
    MeasuredSpace measured(space);
    SearchSpace* graph = &space;
    if (strategy == searchAlgorithms::thetaStar || strategy == searchAlgorithms::lazyThetaStar)
        graph = &measured;
    SearchRegistry registry;
    auto search = registry.create(
        strategy, *graph, source.initialState, work, {1 << 16, 1 << 18, 1 << 26}, memory);
    require(search.query && search.status == SearchCreationStatus::ready, "common query");
    Route route;
    do {
        route.report = search.query->advance(slice);
    } while (route.report.status == SearchStatus::inProgress);
    route.movements = space.statistics();
    route.shortcutRequests = measured.requests;
    route.shortcutRefusals = measured.refusals;
    if (route.report.status == SearchStatus::found) {
        route.path.resize(route.report.pathSize);
        require(search.query->copyPath(route.path) == SearchCopyStatus::copied, "owned path");
        WorkContext context{work, memory};
        double cost = 0;
        for (std::size_t i = 1; i < route.path.size(); ++i) {
            const auto proposal = space.describe(*route.path[i].action, context);
            require(proposal.status == SearchSourceStatus::ready && proposal.transition
                        && proposal.transition->from == route.path[i - 1].state
                        && proposal.transition->target == route.path[i].state,
                    "action reproduces chosen canonical states");
            const auto& p = *proposal.transition;
            const auto candidate =
                prepareMovement(*p.model, p.request, host, {1 << 20, 1e-7, 1e-7}, work, memory);
            require(candidate.status == MovementStatus::ready, "whole body/path revalidation");
            cost += candidate.candidate->program().cost;
        }
        require(cost == route.report.cost, "movement objective preserved");
    }
    return route;
}
// Independent continuous slab oracle for a straight segment and inflated
// closed box. Rest-to-rest cubic translation follows this same segment; this
// oracle does NOT use the runtime trajectory enclosure/subdivision validator.
bool intersects(Vec3 first, Vec3 last, const Aabb& box) {
    const std::array a{first.x, first.y, first.z}, b{last.x, last.y, last.z},
        lo{box.minimum().x, box.minimum().y, box.minimum().z},
        hi{box.maximum().x, box.maximum().y, box.maximum().z};
    double enter = 0, leave = 1;
    for (unsigned i = 0; i < 3; ++i) {
        const auto delta = b[i] - a[i];
        if (delta == 0) {
            if (a[i] < lo[i] || a[i] > hi[i])
                return false;
            continue;
        }
        const auto u = (lo[i] - a[i]) / delta, v = (hi[i] - a[i]) / delta;
        enter = std::max(enter, std::min(u, v));
        leave = std::min(leave, std::max(u, v));
        if (enter > leave)
            return false;
    }
    return true;
}
unsigned reference(Scene& scene, Vec3 start, Vec3 goal) {
    struct Cells final : VolumeCellSink {
        std::vector<VolumeCell> values;
        bool offer(const VolumeCell& c) override {
            if (c.region == VolumeRegion::free)
                values.push_back(c);
            return true;
        }
    } cells;
    WorkBudget work(credits);
    WorkContext context{work, scene.memory};
    require(scene.volume->visit(scene.volume->bounds(), cells, 1 << 20, context).status
                == VolumeStatus::ready,
            "oracle cells");
    const auto first = scene.volume->locate(start, context).cell->id,
               last = scene.volume->locate(goal, context).cell->id;
    const auto size = cells.values.size() + 2;
    std::vector<unsigned> distance(size, std::numeric_limits<unsigned>::max());
    std::deque<std::size_t> queue;
    distance[0] = 0;
    queue.push_back(0);
    const auto position = [&](std::size_t i) {
        return i < 2 ? (i ? goal : start) : cells.values[i - 2].bounds.center();
    };
    const auto face = [](const Aabb& a, const Aabb& b) {
        unsigned touching = 0;
        for (const auto& pair :
             std::array{std::array{a.minimum().x, a.maximum().x, b.minimum().x, b.maximum().x},
                        std::array{a.minimum().y, a.maximum().y, b.minimum().y, b.maximum().y},
                        std::array{a.minimum().z, a.maximum().z, b.minimum().z, b.maximum().z}}) {
            const auto lo = std::max(pair[0], pair[2]), hi = std::min(pair[1], pair[3]);
            if (lo > hi)
                return false;
            touching += lo == hi;
        }
        return touching == 1;
    };
    while (!queue.empty()) {
        const auto from = queue.front();
        queue.pop_front();
        if (from == 1)
            return distance[1];
        for (std::size_t to = 1; to < size; ++to) {
            if (distance[to] != std::numeric_limits<unsigned>::max() || from == to)
                continue;
            const bool edge =
                from == 0
                    ? (to == 1 ? first == last : cells.values[to - 2].id == first)
                    : (to == 1 ? cells.values[from - 2].id == last
                               : face(cells.values[from - 2].bounds, cells.values[to - 2].bounds));
            if (!edge)
                continue;
            bool clear = true;
            for (const auto& obstacle : scene.geometry.solids)
                if (intersects(position(from),
                               position(to),
                               box(obstacle.minimum() - scene.host.shape.envelope().maximum(),
                                   obstacle.maximum() - scene.host.shape.envelope().minimum())))
                    clear = false;
            if (clear) {
                distance[to] = distance[from] + 1;
                queue.push_back(to);
            }
        }
    }
    return std::numeric_limits<unsigned>::max();
}
void generation() {
    Scene scene;
    scene.build();
    WorkBudget work(credits);
    VolumeMovementBuild source;
    {
        const std::array<VolumeMovementVariant, 2> variants{{{{}, 0}, {{.5, 0, 0}, 9}}};
        const std::array<double, 2> a{1, 2};
        const std::array<double, 1> b{3};
        const std::array<MovementChoice, 2> choices{{{scene.model, 100, a}, {scene.model, 100, b}}};
        source = buildVolumeMovementSource(*scene.volume,
                                           at({2, 3, 4}),
                                           at({12, 13, 14}),
                                           variants,
                                           choices,
                                           {1},
                                           caps,
                                           {25, 2},
                                           work,
                                           scene.memory);
    }
    require(source.status == SearchSourceStatus::ready && source.statistics.variants == 2
                && source.statistics.choices == 3,
            "owned copied profile choices/variants");
    WorkContext context{work, scene.memory};
    Collect edges;
    require(source.source->expand(source.initialState, edges, context) == SearchSourceStatus::ready
                && edges.values.size() == 9,
            "same leaf direct plus center variants and all durations");
    std::set<std::uint64_t> actions;
    bool dynamic = false;
    for (const auto& edge : edges.values) {
        require(actions.insert(edge.action.value).second, "no action identity alias");
        const auto lookup = source.source->describe(edge.action, context);
        require(lookup.status == SearchSourceStatus::ready && lookup.transition
                    && lookup.transition->request.initial == edge.request.initial
                    && lookup.transition->request.terminal == edge.request.terminal
                    && lookup.transition->request.duration == edge.request.duration,
                "deterministic action after input config destruction");
        const auto state = source.source->state(edge.target, context);
        require(state.state == edge.request.terminal, "canonical complete endpoint");
        dynamic = dynamic || edge.request.terminal.hostState == 9;
    }
    require(dynamic, "host-state/velocity variant not merged by position");
    View opaque(*scene.volume, std::numeric_limits<std::uint32_t>::max());
    auto remapped = buildVolumeMovementSource(opaque,
                                              at({2, 3, 4}),
                                              at({12, 13, 14}),
                                              scene.variants,
                                              scene.choices,
                                              {1},
                                              caps,
                                              {25, 3},
                                              work,
                                              scene.memory);
    Collect entry;
    require(remapped.source->expand({0}, entry, context) == SearchSourceStatus::ready,
            "opaque provider entry");
    const auto center = std::find_if(entry.values.begin(),
                                     entry.values.end(),
                                     [](const auto& edge) { return edge.target.value >= 2; });
    require(center != entry.values.end()
                && center->target.value
                       == std::uint64_t{2} + std::numeric_limits<std::uint32_t>::max(),
            "largest opaque cell ID never aliases anchors");
    Collect finish;
    require(remapped.source->expand(center->target, finish, context) == SearchSourceStatus::ready
                && !finish.values.empty(),
            "large identity source arithmetic");
    require(remapped.source->describe(finish.values.front().action, context).transition->from
                == center->target,
            "large action stride round trip");
    Scene varied;
    varied.geometry.solids = {box({6, 6, 6}, {10, 10, 10})};
    varied.build();
    View order(*varied.volume);
    auto ordered = buildVolumeMovementSource(order,
                                             at({1, 8, 8}),
                                             at({15, 8, 8}),
                                             varied.variants,
                                             varied.choices,
                                             {1},
                                             caps,
                                             {25, 4},
                                             work,
                                             varied.memory);
    WorkContext other{work, varied.memory};
    Collect root;
    require(ordered.source->expand({0}, root, other) == SearchSourceStatus::ready,
            "alternate ordered provider entry");
    Collect neighbors;
    require(ordered.source->expand(root.values.front().target, neighbors, other)
                    == SearchSourceStatus::ready
                && neighbors.values.size() > 1,
            "alternate provider has actual neighbor enumeration");
    for (const auto& edge : neighbors.values) {
        const auto decoded = ordered.source->describe(edge.action, other);
        require(decoded.status == SearchSourceStatus::ready
                    && decoded.transition->target == edge.target,
                "action identity independent of varying provider visit order");
    }
}
void routes() {
    for (bool vertical : {false, true})
        for (bool reverse : {false, true}) {
            Scene scene;
            scene.geometry.solids = {vertical ? box({6, 0, 0}, {10, 12, 16})
                                              : box({6, 0, 0}, {10, 16, 12})};
            scene.build();
            WorkBudget work(credits);
            const auto start = reverse ? Vec3{15, 8, 8} : Vec3{1, 8, 8},
                       goal = reverse ? Vec3{1, 8, 8} : Vec3{15, 8, 8};
            auto source = scene.source(work, caps, at(start), at(goal));
            const auto result = solve(source, scene.host, work, scene.memory, reverse ? 1 : 7);
            require(result.report.status == SearchStatus::found
                        && result.report.cost == 2. * reference(scene, start, goal),
                    "independent body-inflated BFS optimum, both 3D detours/directions");
            std::printf(
                "volume movement vertical=%d reverse=%d path=%zu cost=%.17g work=%llu peak=%zu proposed=%llu refused=%llu\n",
                vertical,
                reverse,
                result.path.size(),
                result.report.cost,
                static_cast<unsigned long long>(work.used()),
                result.report.statistics.peakBytes,
                static_cast<unsigned long long>(result.movements.proposed),
                static_cast<unsigned long long>(result.movements.refused));
        }
    Scene narrow;
    narrow.geometry.solids = {box({6, 0, 0}, {10, 7, 16}), box({6, 9, 0}, {10, 16, 16})};
    narrow.build(5);
    narrow.host.shape = studio::simulation::BodyBoxes({.2, 1.2, .2});
    WorkBudget work(credits);
    auto source = narrow.source(work);
    const auto blocked = solve(source, narrow.host, work, narrow.memory);
    require(blocked.report.status == SearchStatus::noPath && blocked.movements.refused > 0,
            "point corridor not admitted for an oversized body");
}
void availability() {
    for (bool missing : {false, true}) {
        Scene scene;
        (missing ? scene.geometry.missing : scene.geometry.solids)
            .push_back(box({7, 0, 0}, {9, 16, 16}));
        scene.build();
        WorkBudget work(credits);
        auto source = scene.source(work);
        require(solve(source, scene.host, work, scene.memory).report.status
                    == (missing ? SearchStatus::missingData : SearchStatus::noPath),
                "partial physical graph never becomes false impossibility");
    }
    Scene scene;
    scene.geometry.missing = {box({0, 0, 12}, {16, 16, 16})};
    scene.build();
    WorkBudget work(credits);
    auto known = scene.source(work, caps, at({1, 2, 2}), at({15, 2, 2}));
    require(solve(known, scene.host, work, scene.memory).report.status == SearchStatus::found,
            "known body route despite absent regions elsewhere");
    Scene empty;
    empty.build();
    auto equal = empty.source(work, caps, at({8, 8, 8}), at({8, 8, 8}));
    require(equal.initialState == equal.goalState, "full state equality is already at goal");
    require(solve(equal, empty.host, work, empty.memory).report.pathSize == 1,
            "no fabricated movement when already at goal");
    auto dynamic = empty.source(work, caps, at({8, 8, 8}), at({8, 8, 8}, {.5, 0, 0}));
    require(dynamic.initialState != dynamic.goalState,
            "position equality cannot merge velocity states");
    require(solve(dynamic, empty.host, work, empty.memory).report.status == SearchStatus::found,
            "same-position dynamic movement remains searchable");
}
struct Model final : MovementModel {
    std::shared_ptr<const MovementModel> base;
    SourceRevision version{70, 1};
    bool priceDirectedRange{};
    explicit Model(std::shared_ptr<const MovementModel> base) : base(std::move(base)) {}
    SourceRevision revision() const noexcept override {
        return version;
    }
    MovementPrediction
    predict(const MovementRequest& r, Vec3 gravity, WorkContext& c) const override {
        auto prediction = base->predict(r, gravity, c);
        if (priceDirectedRange && prediction.status == MovementStatus::ready
            && r.initial.position.x < r.terminal.position.x
            && (r.terminal.position - r.initial.position).length() > 10)
            prediction.program.cost = 100;
        return prediction;
    }
    MovementSampleResult
    sample(const MovementCandidate& m, double t, WorkContext& c) const override {
        return base->sample(m, t, c);
    }
    MovementBoundsResult
    bounds(const MovementCandidate& m, double a, double b, WorkContext& c) const override {
        return base->bounds(m, a, b, c);
    }
};
void thetaActions(bool includeLazy = false) {
    Scene scene;
    scene.geometry.solids = {box({7, 0, 13}, {9, 2, 15})};
    scene.build();
    using Clock = std::chrono::steady_clock;
    const auto compare = [&](std::string_view strategy) {
        WorkBudget work(credits);
        auto built = scene.source(work, caps, at({1, 4, 3}), at({15, 7, 10}));
        const auto start = Clock::now();
        auto route = solve(built, scene.host, work, scene.memory, 7, strategy);
        const auto elapsed = std::chrono::duration<double, std::milli>(Clock::now() - start);
        std::printf(
            "any-angle mode=%.*s steps=%zu cost=%.17g work=%llu peak=%zu shortcuts=%zu elapsed_ms=%.3f\n",
            static_cast<int>(strategy.size()),
            strategy.data(),
            route.path.size(),
            route.report.cost,
            static_cast<unsigned long long>(work.used()),
            route.report.statistics.peakBytes,
            route.shortcutRequests,
            elapsed.count());
        return route;
    };
    const auto ordinary = compare(searchAlgorithms::aStar);
    const auto theta = compare(searchAlgorithms::thetaStar);
    require(ordinary.report.status == SearchStatus::found && ordinary.path.size() > 2
                && theta.report.status == SearchStatus::found && theta.path.size() == 2
                && theta.report.cost < ordinary.report.cost && theta.shortcutRequests > 0,
            "clear diagonal uses a stable and physically executable any-angle action");
    if (includeLazy) {
        const auto lazy = compare(searchAlgorithms::lazyThetaStar);
        require(lazy.report.status == SearchStatus::found && lazy.path.size() == 2
                    && lazy.report.cost == theta.report.cost && lazy.shortcutRequests > 0
                    && lazy.shortcutRequests < theta.shortcutRequests,
                "deferred search confirms fewer shortcuts and preserves the direct action");
    }
}

void thetaClearance(std::string_view strategy = searchAlgorithms::thetaStar) {
    Scene scene;
    scene.build();
    WorkBudget work(credits);
    WorkContext context{work, scene.memory};
    auto built = scene.source(work);
    MovementSearchSpace clear(
        *built.source, scene.host, built.goalState, {1 << 20, 1e-7, 1e-7}, {27, 1});
    require(bool(clear.shortcut(built.initialState, built.goalState, context).transition),
            "open volume admits the full body");
    scene.host.obstacles = {box({7, 7, 8.1}, {9, 9, 8.3})};
    ++scene.host.version.revision;
    MovementSearchSpace blocked(
        *built.source, scene.host, built.goalState, {1 << 20, 1e-7, 1e-7}, {27, 2});
    const auto refused = blocked.shortcut(built.initialState, built.goalState, context);
    require(refused.status == SearchSourceStatus::ready && !refused.transition
                && blocked.statistics().refused == 1,
            "visible center line cannot bypass a body collision");

    Scene detour;
    detour.geometry.solids = {box({7, 0, 0}, {9, 12, 12})};
    detour.build();
    auto alternative = detour.source(work);
    MovementSearchSpace covered(
        *alternative.source, detour.host, alternative.goalState, {1 << 20, 1e-7, 1e-7}, {28, 1});
    const auto straight =
        covered.shortcut(alternative.initialState, alternative.goalState, context);
    require(straight.status == SearchSourceStatus::ready && !straight.transition
                && covered.statistics().proposed == 0,
            "occupied leaves eliminate the geometric shortcut before physics");
    const auto route = solve(alternative, detour.host, work, detour.memory, 7, strategy);
    require(route.report.status == SearchStatus::found && route.path.size() > 2,
            "ordinary transitions still allow a validated detour");
    if (strategy == searchAlgorithms::lazyThetaStar) {
        Scene physical;
        physical.geometry.solids = {box({7, 0, 13}, {9, 2, 15})};
        physical.build();
        physical.host.obstacles.push_back(box({7, 7, 8.1}, {9, 9, 8.3}));
        ++physical.host.version.revision;
        auto source = physical.source(work);
        const auto repaired = solve(source, physical.host, work, physical.memory, 1, strategy);
        require(repaired.report.status == SearchStatus::found && repaired.path.size() > 2
                    && repaired.shortcutRefusals > 0,
                "a deferred body refusal repairs the route to a validated detour");
    }
}

void thetaCosts(std::string_view strategy = searchAlgorithms::thetaStar) {
    Scene scene;
    scene.geometry.solids = {box({7, 0, 13}, {9, 2, 15})};
    scene.build();
    auto model = std::make_shared<Model>(scene.model);
    model->priceDirectedRange = true;
    scene.choices.front().model = model;
    const auto route = [&](MovementState from, MovementState target) {
        WorkBudget work(credits);
        auto source = scene.source(work, caps, from, target);
        WorkContext context{work, scene.memory};
        MovementSearchSpace space(
            *source.source, scene.host, source.goalState, {1 << 20, 1e-7, 1e-7}, {27, 1});
        const auto direct = space.shortcut(source.initialState, source.goalState, context);
        require(direct.status == SearchSourceStatus::ready && direct.transition,
                "the geometrically available chord has a real model cost in both directions");
        return std::pair{direct.transition->cost,
                         solve(source, scene.host, work, scene.memory, 7, strategy)};
    };
    const auto first = at({1, 4, 3}), last = at({15, 7, 10});
    const auto [expensive, forward] = route(first, last);
    const auto [cheap, backward] = route(last, first);
    require(forward.report.status == SearchStatus::found
                && backward.report.status == SearchStatus::found && forward.report.cost < expensive
                && forward.path.size() > 2 && backward.report.cost == cheap
                && backward.path.size() == 2,
            "a viable shortcut only replaces the ordinary path when its directed cost improves it");
}

struct DeferredGraph final : SearchSpace, SearchShortcutSource {
    SourceRevision version{80, 1};
    std::size_t checks{};
    bool freeAlternatives{}, editOnCheck{};
    SourceRevision revision() const noexcept override {
        return version;
    }
    SearchEvaluation evaluate(SearchState state, WorkContext&) override {
        return {SearchSourceStatus::ready, state.value == 3, 0};
    }
    SearchSourceStatus
    expand(SearchState state, SearchTransitionSink& sink, WorkContext&) override {
        bool accepted = true;
        if (state.value == 0)
            accepted = sink.offer({{1}, {10}, freeAlternatives ? 0.0 : 1.0, 0})
                       && sink.offer({{2}, {20}, freeAlternatives ? 0.0 : 2.0, 0});
        else if (state.value == 1)
            accepted = sink.offer({{3}, {13}, 9, 0});
        else if (state.value == 2)
            accepted = sink.offer({{3}, {23}, freeAlternatives ? 0.0 : 1.0, 0});
        return accepted ? SearchSourceStatus::ready : SearchSourceStatus::invalid;
    }
    bool supportsShortcuts() const noexcept override {
        return true;
    }
    SearchShortcutLookup shortcut(SearchState from, SearchState target, WorkContext&) override {
        require(from.value == 0 && target.value == 3, "only the deferred goal chord is tested");
        ++checks;
        if (editOnCheck)
            ++version.revision;
        return {SearchSourceStatus::ready, SearchTransition{target, {30}, 8, 0}};
    }
};

void lazyPriorities() {
    SearchRegistry registry;
    Memory memory;
    for (bool freeAlternatives : {false, true}) {
        DeferredGraph graph;
        graph.freeAlternatives = freeAlternatives;
        WorkBudget work(100);
        auto query = registry.create(
            searchAlgorithms::lazyThetaStar, graph, {0}, work, {4, 8, 1 << 16}, memory);
        require(bool(query.query), "deferred graph query");
        const auto step = [&] { return query.query->advance(1); };
        require(step().status == SearchStatus::inProgress && step().statistics.expansions == 2
                    && graph.checks == 0,
                "expansion queues a conjecture without validating or publishing it");
        const auto third = step();
        if (freeAlternatives) {
            require(third.statistics.expansions == 3 && graph.checks == 0,
                    "a real zero-cost label supersedes the conjecture");
        } else {
            require(third.status == SearchStatus::inProgress && third.statistics.expansions == 2
                        && graph.checks == 1 && step().statistics.expansions == 3,
                    "confirm the optimistic goal then queue its actual rank behind another state");
        }
        const auto goal = step();
        std::array<SearchPathStep, 3> path{};
        require(goal.status == SearchStatus::found && goal.cost == (freeAlternatives ? 0 : 3)
                    && goal.statistics.staleEntries == (freeAlternatives ? 1u : 0u)
                    && query.query->copyPath(path) == SearchCopyStatus::copied
                    && path[1].state == SearchState{2} && path[2].action == SearchAction{23},
                "only the current confirmed ticket can publish the better ordinary path");
    }
}

void thetaLimits(std::string_view strategy = searchAlgorithms::thetaStar) {
    Scene scene;
    scene.build();
    WorkBudget build(credits);
    auto source = scene.source(build);
    MovementSearchSpace space(
        *source.source, scene.host, source.goalState, {1 << 20, 1e-7, 1e-7}, {27, 1});
    SearchRegistry registry;
    const auto open = [&](SearchSpace& graph, WorkBudget& work) {
        auto query = registry.create(
            strategy, graph, source.initialState, work, {32, 64, 1 << 16}, scene.memory);
        require(bool(query.query), "Theta* registry returns a query with typed results");
        return std::move(query.query);
    };
    WorkBudget none(0);
    require(open(space, none)->advance(1).status == SearchStatus::workLimit,
            "Theta* shares the caller's work grant");
    VolumeSearchSpace geometric(*scene.volume, {1, 8, 8}, {15, 8, 8}, 1 << 20, {29, 1});
    require(open(geometric, build)->advance(1).status == SearchStatus::unsupported,
            "a source without an executable shortcut capability refuses the strategy");
    auto query = open(space, build);
    require(query->advance(1).status == SearchStatus::inProgress,
            "query can suspend between frames");
    ++scene.host.version.revision;
    require(query->advance(1).status == SearchStatus::stale && query->report().pathSize == 0,
            "world revision retires the search before an old action can publish");
    if (strategy == searchAlgorithms::lazyThetaStar) {
        DeferredGraph graph;
        graph.editOnCheck = true;
        auto pending = open(graph, build);
        require(pending->advance(2).status == SearchStatus::inProgress && graph.checks == 0,
                "confirmation waits for the next slice");
        std::array<SearchPathStep, 3> output{};
        require(pending->advance(1).status == SearchStatus::stale && graph.checks == 1
                    && pending->copyPath(output) == SearchCopyStatus::notReady,
                "an edit inside the confirmation callback invalidates the candidate goal");
    }
}
void validity() {
    Scene scene;
    scene.build();
    WorkBudget work(credits);
    const auto build = [&](std::span<const VolumeMovementVariant> variants,
                           std::span<const MovementChoice> choices,
                           VolumeMovementLimits limits = caps) {
        return buildVolumeMovementSource(*scene.volume,
                                         at({1, 8, 8}),
                                         at({15, 8, 8}),
                                         variants,
                                         choices,
                                         {1},
                                         limits,
                                         {25, 1},
                                         work,
                                         scene.memory);
    };
    require(build({}, scene.choices).status == SearchSourceStatus::invalid,
            "empty canonical variants refused");
    auto bad = scene.variants;
    bad[0].velocity.x = std::numeric_limits<double>::quiet_NaN();
    require(build(bad, scene.choices).status == SearchSourceStatus::invalid,
            "nonfinite variant refused");
    require(build(scene.variants,
                  scene.choices,
                  {1 << 20, 1 << 20, std::numeric_limits<std::uint64_t>::max()})
                    .status
                == SearchSourceStatus::numericRange,
            "action stride product overflow refuses without aliasing");
    const std::array<double, 1> invalidDuration{0};
    const std::array<MovementChoice, 1> invalid{{{scene.model, 100, invalidDuration}}};
    require(build(scene.variants, invalid).status == SearchSourceStatus::invalid,
            "invalid duration refused");
    auto model = std::make_shared<Model>(scene.model);
    const std::array<MovementChoice, 1> choices{{{model, 100, scene.durations}}};
    auto source = build(scene.variants, choices);
    WorkContext context{work, scene.memory};
    struct Change final : MovementTransitionSink {
        Model& model;
        explicit Change(Model& model) : model(model) {}
        bool offer(const MovementTransition&) override {
            ++model.version.revision;
            return true;
        }
    } change(*model);
    require(source.source->expand({0}, change, context) == SearchSourceStatus::stale,
            "model mutation during emission invalidates source");
    require(source.source->state({0}, context).status == SearchSourceStatus::stale,
            "obsolete source cannot resume");
    const std::array<VolumeMovementVariant, 2> multiple{{{{}, 0}, {{.25, 0, 0}, 1}}};
    auto incomingModel = std::make_shared<Model>(scene.model);
    const std::array<MovementChoice, 1> incomingChoices{{{incomingModel, 100, scene.durations}}};
    auto incoming = build(multiple, incomingChoices);
    struct ChangeIncoming final : MovementTransitionSink {
        Model& model;
        unsigned cells{};
        explicit ChangeIncoming(Model& model) : model(model) {}
        bool offer(const MovementTransition& row) override {
            if (row.from.value >= 2) {
                ++cells;
                ++model.version.revision;
            }
            return true;
        }
    } incomingChange(*incomingModel);
    require(incoming.source->incoming({1}, incomingChange, context) == SearchSourceStatus::stale
                && incomingChange.cells == 1
                && incoming.source->state({0}, context).status == SearchSourceStatus::stale,
            "incoming model mutation stops before publishing the next departure variant");
    struct Reenter final : MovementTransitionSink {
        MovementSource& source;
        WorkContext& context;
        bool metadata;
        Reenter(MovementSource& source, WorkContext& context, bool metadata)
            : source(source), context(context), metadata(metadata) {}
        bool offer(const MovementTransition&) override {
            if (metadata)
                static_cast<void>(source.exhaustionStatus());
            else
                static_cast<void>(source.state({0}, context));
            return true;
        }
    };
    for (bool metadata : {false, true}) {
        auto recursive = scene.source(work);
        Reenter reenter(*recursive.source, context, metadata);
        require(recursive.source->expand({0}, reenter, context) == SearchSourceStatus::invalid
                    && recursive.source->state({0}, context).status == SearchSourceStatus::invalid,
                "ignored recursive source/metadata fault stays latched");
    }
    auto regular = scene.source(work);
    require(regular.source->describe({std::numeric_limits<std::uint64_t>::max()}, context).status
                == SearchSourceStatus::invalid,
            "invalid source/action identity cannot publish proposal");
    View view(*scene.volume);
    auto stale = buildVolumeMovementSource(view,
                                           at({1, 8, 8}),
                                           at({15, 8, 8}),
                                           scene.variants,
                                           scene.choices,
                                           {1},
                                           caps,
                                           {25, 5},
                                           work,
                                           scene.memory);
    ++view.version.revision;
    const auto obsolete = stale.source->state({0}, context);
    require(obsolete.status == SearchSourceStatus::stale && !obsolete.state
                && stale.source->exhaustionStatus() == SearchSourceStatus::stale,
            "edited Volume refuses endpoints and terminal completeness");
}
void resources() {
    Scene scene;
    scene.geometry.solids = {box({6, 6, 6}, {10, 10, 10})};
    scene.build();
    const auto world = scene.memory.live;
    WorkBudget work(credits);
    auto source = scene.source(work);
    require(source.status == SearchSourceStatus::ready
                && source.statistics.residentBytes == scene.memory.live - world,
            "owned config counted independently of Volume");
    const auto buildWork = source.statistics.work, retained = source.statistics.residentBytes;
    const auto result = solve(source, scene.host, work, scene.memory);
    require(result.report.status == SearchStatus::found && scene.memory.live == world + retained,
            "query leaves only shared config/map");
    WorkBudget construction(credits);
    auto fresh = scene.source(construction);
    WorkBudget oneLess(result.report.statistics.work - buildWork - 1);
    require(solve(fresh, scene.host, oneLess, scene.memory).report.status
                == SearchStatus::workLimit,
            "one query credit short refuses without budget growth");
    fresh.source.reset();
    std::printf(
        "volume movement world=%zu config=%zu source-control=%zu query-peak=%zu states=%zu work=%llu\n",
        world,
        retained,
        source.statistics.controlBytes,
        result.report.statistics.peakBytes,
        result.report.statistics.states,
        static_cast<unsigned long long>(work.used()));
    source.source.reset();
    require(scene.memory.live == world, "source releases copied config without touching world");
    WorkBudget shortWork(buildWork - 1);
    auto shortBuild = scene.source(shortWork);
    require(shortBuild.status == SearchSourceStatus::workLimit && !shortBuild.source
                && scene.memory.live == world,
            "build credit one short has no partial source");
    require(scene.source(work, {0, 1 << 20, 1024}).status == SearchSourceStatus::memoryLimit
                && scene.memory.live == world,
            "retained config cap includes growth");
    scene.memory.refuse = true;
    const auto refused = scene.source(work);
    scene.memory.refuse = false;
    require(refused.status == SearchSourceStatus::allocationFailure && !refused.source
                && scene.memory.live == world,
            "upstream allocation refusal without leak");
    auto limited = scene.source(work, {1 << 20, 1 << 20, 1});
    require(solve(limited, scene.host, work, scene.memory).report.status
                == SearchStatus::stateLimit,
            "proposal cap refuses, never truncates to noPath");
    auto scratch = scene.source(work, {1 << 20, 0, 1024});
    require(solve(scratch, scene.host, work, scene.memory).report.status
                == SearchStatus::memoryLimit,
            "source traversal and sorting scratch share explicit cap");
    auto runtime = scene.source(work);
    WorkContext context{work, scene.memory};
    Collect sink;
    scene.memory.refuse = true;
    const auto allocation = runtime.source->expand({0}, sink, context);
    scene.memory.refuse = false;
    require(allocation == SearchSourceStatus::allocationFailure && sink.values.empty(),
            "runtime allocation refusal never emits a partial ready graph");
}
std::array<MovementState, 5> portStates() {
    return {at({1, 2, 2}), at({4, 2, 2}), at({7, 2, 2}), at({10, 2, 2}), at({13, 2, 2})};
}
VolumeMovementBuild portsSource(Scene& scene,
                                std::span<const MovementState> ports,
                                WorkBudget& work,
                                VolumeMovementLimits limits = caps) {
    return buildVolumeMovementSource(*scene.volume,
                                     ports,
                                     {0},
                                     {ports.empty() ? 0 : ports.size() - 1},
                                     scene.variants,
                                     scene.choices,
                                     {1},
                                     limits,
                                     {25, 8},
                                     work,
                                     scene.memory);
}
void portsValues() {
    Scene scene;
    scene.build();
    WorkBudget work(credits);
    WorkContext context{work, scene.memory};
    const auto expected = portStates();
    VolumeMovementBuild source;
    {
        auto input = expected;
        input[2] = input[1];
        input[2].velocity = {.5, 0, 0};
        input[2].hostState = 17;
        source = portsSource(scene, input, work);
        require(source.status == SearchSourceStatus::ready && source.initialState == SearchState{0}
                    && source.goalState == SearchState{4},
                "explicit multi-port endpoints");
        input.fill(at({-100, -100, -100}));
    }
    for (std::size_t i = 0; i < expected.size(); ++i) {
        auto value = expected[i];
        if (i == 2) {
            value = expected[1];
            value.velocity = {.5, 0, 0};
            value.hostState = 17;
        }
        require(source.source->state({i}, context).state == value,
                "source owns complete anchor states after table retirement");
    }
    auto duplicate = expected;
    duplicate[4] = duplicate[0];
    auto equal = portsSource(scene, duplicate, work);
    require(equal.initialState != equal.goalState
                && equal.source->state({0}, context).state
                       == equal.source->state({4}, context).state,
            "equal full states remain distinct explicit port identities");
    const std::array single{at({1, 2, 2})};
    auto one = portsSource(scene, single, work);
    require(one.source && one.source->state({1}, context).state == at({8, 8, 8}),
            "single-port center ID one is not mistaken for legacy terminal");
    const auto invalid = [&](std::span<const MovementState> ports, SearchState a, SearchState b) {
        return buildVolumeMovementSource(*scene.volume,
                                         ports,
                                         a,
                                         b,
                                         scene.variants,
                                         scene.choices,
                                         {1},
                                         caps,
                                         {25, 9},
                                         work,
                                         scene.memory);
    };
    require(invalid({}, {0}, {0}).status == SearchSourceStatus::invalid
                && invalid(expected, {5}, {0}).status == SearchSourceStatus::invalid
                && invalid(expected, {0}, {UINT64_MAX}).status == SearchSourceStatus::invalid,
            "empty/out-of-table endpoints refused before access");
    for (bool support : {false, true}) {
        auto bad = expected;
        if (support)
            bad[2].support = MovementSupport{3};
        else
            bad[2].velocity.y = std::numeric_limits<double>::infinity();
        const auto result = invalid(bad, {0}, {4});
        require(result.status == SearchSourceStatus::invalid && !result.source,
                "every supplied anchor validates, including non-endpoints");
    }
    auto empty = buildVolumeMovementSource(*scene.volume,
                                           expected,
                                           {0},
                                           {4},
                                           scene.variants,
                                           {},
                                           {1},
                                           caps,
                                           {25, 10},
                                           work,
                                           scene.memory);
    Collect none;
    require(empty.source && empty.source->expand({2}, none, context) == SearchSourceStatus::ready
                && none.values.empty(),
            "empty effective selection creates no transitions");
    std::array<Vec3, 3> positions{{{1, 2, 2}, {4, 2, 2}, {7, 2, 2}}};
    VolumeSearchSpace geometry(*scene.volume, VolumeSearchPorts{positions, {2}}, 1 << 20, {25, 11});
    VolumeSearchSpace legacy(*scene.volume, {}, {}, 1 << 20, {25, 16});
    require(legacy.evaluate({0}, context).goal,
            "legacy empty-brace point arguments remain unambiguous");
    require(!geometry.evaluate({0}, context).goal && geometry.evaluate({2}, context).goal,
            "geometric multi-port goal is explicit");
}
void portsIncidence() {
    Scene scene;
    scene.geometry.solids = {box({6, 6, 6}, {10, 10, 10})};
    scene.build(2);
    WorkBudget work(credits);
    WorkContext context{work, scene.memory};
    struct Cells final : VolumeCellSink {
        std::vector<VolumeCell> values;
        bool offer(const VolumeCell& cell) override {
            if (cell.region == VolumeRegion::free)
                values.push_back(cell);
            return true;
        }
    } cells;
    require(scene.volume->visit(scene.volume->bounds(), cells, 1 << 20, context).status
                == VolumeStatus::ready,
            "independent finite cell directory");
    const std::array ports{at({1, 2, 2}),
                           at({4, 2, 2}),
                           at({13, 2, 2}),
                           at({13, 14, 14}),
                           at({4, 2, 2}, {.25, 0, 0}, 7)};
    const std::array<VolumeMovementVariant, 2> variants{{{{}, 0}, {{.5, 0, 0}, 9}}};
    const std::array<double, 2> times{1, 2};
    const std::array<MovementChoice, 2> choices{
        {{scene.model, 5, times}, {scene.model, 20, scene.durations}}};
    for (auto mask : {0U, UINT32_MAX}) {
        View provider(*scene.volume, mask);
        auto source = buildVolumeMovementSource(
            provider, ports, {0}, {3}, variants, choices, {1}, caps, {25, 12}, work, scene.memory);
        require(bool(source.source), "multi-port incidence source");
        const auto resident = scene.memory.live;
        struct Node {
            SearchState id;
            MovementState state;
            VolumeCell cell;
            bool port;
        };
        std::vector<Node> nodes;
        for (std::size_t i = 0; i < ports.size(); ++i)
            nodes.push_back(
                {{i}, ports[i], *scene.volume->locate(ports[i].position, context).cell, true});
        for (const auto& cell : cells.values)
            for (std::size_t v = 0; v < variants.size(); ++v)
                nodes.push_back(
                    {{ports.size() + std::uint64_t(cell.id.value ^ mask) * variants.size() + v},
                     at(cell.bounds.center(), variants[v].velocity, variants[v].hostState),
                     cell,
                     false});
        std::sort(nodes.begin(), nodes.end(), [](const Node& a, const Node& b) {
            return a.id.value < b.id.value;
        });
        const auto face = [](const Aabb& a, const Aabb& b) {
            const auto lo = Vec3{std::max(a.minimum().x, b.minimum().x),
                                 std::max(a.minimum().y, b.minimum().y),
                                 std::max(a.minimum().z, b.minimum().z)};
            const auto hi = Vec3{std::min(a.maximum().x, b.maximum().x),
                                 std::min(a.maximum().y, b.maximum().y),
                                 std::min(a.maximum().z, b.maximum().z)};
            return lo.x <= hi.x && lo.y <= hi.y && lo.z <= hi.z
                   && ((lo.x == hi.x) + (lo.y == hi.y) + (lo.z == hi.z) == 1);
        };
        using Key = std::tuple<std::uint64_t, std::uint64_t, std::uint64_t>;
        std::map<Key, MovementTransition> expected, outgoing, incoming;
        const auto key = [](const MovementTransition& e) {
            return Key{e.from.value, e.target.value, e.action.value};
        };
        for (const auto& from : nodes) {
            std::uint64_t ordinal{};
            for (const auto& to : nodes) {
                const bool connected = from.port || to.port
                                           ? from.cell.id == to.cell.id && from.id != to.id
                                           : face(from.cell.bounds, to.cell.bounds);
                if (!connected)
                    continue;
                const auto distance = (to.state.position - from.state.position).length();
                for (const auto& choice : choices)
                    for (auto duration : choice.durations) {
                        if (distance > choice.maximumDistance)
                            continue;
                        MovementTransition row{
                            from.id,
                            to.id,
                            {from.id.value * caps.maximumProposalsPerState + ordinal++},
                            choice.model,
                            {from.state, to.state, {1}, duration}};
                        require(expected.emplace(key(row), row).second,
                                "independent action uniqueness");
                    }
            }
            Collect sink;
            require(source.source->expand(from.id, sink, context) == SearchSourceStatus::ready,
                    "multi-port outgoing enumeration");
            for (const auto& row : sink.values)
                require(outgoing.emplace(key(row), row).second, "no duplicated outgoing proposal");
        }
        for (const auto& node : nodes) {
            Collect sink;
            require(source.source->incoming(node.id, sink, context) == SearchSourceStatus::ready,
                    "all multi-port predecessor directions");
            for (const auto& row : sink.values) {
                require(row.target == node.id && incoming.emplace(key(row), row).second,
                        "incoming target/uniqueness");
                const auto decoded = source.source->describe(row.action, context);
                require(decoded.transition && key(*decoded.transition) == key(row)
                            && decoded.transition->request.initial == row.request.initial
                            && decoded.transition->request.terminal == row.request.terminal,
                        "incoming action describes original forward request");
            }
        }
        const auto verify = [&](const auto& actual) {
            require(actual.size() == expected.size() && !actual.empty(),
                    "exhaustive incidence cardinality");
            for (const auto& [k, row] : actual) {
                const auto it = expected.find(k);
                require(it != expected.end() && row.model == it->second.model
                            && row.request.initial == it->second.request.initial
                            && row.request.terminal == it->second.request.terminal
                            && row.request.duration == it->second.request.duration
                            && row.request.body.value == 1,
                        "independent graph/model/duration/horizon/state oracle");
            }
        };
        verify(outgoing);
        verify(incoming);
        require(scene.memory.live == resident, "no retained per-cell or reverse adjacency cache");
        std::printf("ports incidence nodes=%zu proposals=%zu mask=%u work=%llu\n",
                    nodes.size(),
                    expected.size(),
                    mask,
                    static_cast<unsigned long long>(work.used()));
    }
}
void portsRoutes() {
    Scene scene;
    scene.build();
    scene.choices[0].maximumDistance = 3.25;
    const auto ports = portStates();
    WorkBudget work(credits);
    auto source = portsSource(scene, ports, work);
    auto route = solve(source, scene.host, work, scene.memory);
    require(route.report.status == SearchStatus::found && route.path.size() == ports.size(),
            "physical route requires all five ports, unreachable leaf center");
    for (std::size_t i = 0; i < ports.size(); ++i)
        require(route.path[i].state == SearchState{i}, "canonical five-port chain");
    auto reverse = buildVolumeMovementSource(*scene.volume,
                                             ports,
                                             {4},
                                             {0},
                                             scene.variants,
                                             scene.choices,
                                             {1},
                                             caps,
                                             {25, 13},
                                             work,
                                             scene.memory);
    auto reversed = solve(reverse, scene.host, work, scene.memory);
    require(reversed.report.status == SearchStatus::found && reversed.path.size() == ports.size(),
            "former terminal ports retain outgoing and former initial incoming");
    // Consume the new overload as an actual child of the existing composition,
    // not only as a standalone query. Both directional transfer rows retain
    // original models and full endpoint requests through describe/preparation.
    auto left = buildVolumeMovementSource(*scene.volume,
                                          std::span{ports}.first(3),
                                          {0},
                                          {2},
                                          scene.variants,
                                          scene.choices,
                                          {1},
                                          caps,
                                          {25, 20},
                                          work,
                                          scene.memory);
    auto right = buildVolumeMovementSource(*scene.volume,
                                           std::span{ports}.last(2),
                                           {0},
                                           {1},
                                           scene.variants,
                                           scene.choices,
                                           {1},
                                           caps,
                                           {25, 21},
                                           work,
                                           scene.memory);
    require(left.source && right.source, "two independently owned port tables");
    const auto rightStart = JoinedMovementSource::stateId(MovementSourceSlot::second, {0});
    const auto rightGoal = JoinedMovementSource::stateId(MovementSourceSlot::second, {1});
    require(rightStart && rightGoal, "tagged port identities");
    const std::array<MovementSourceLink, 2> links{
        {{{2}, *rightStart, scene.model, 2}, {*rightStart, {2}, scene.model, 2}}};
    const std::array<std::size_t, 2> incoming{1, 0};
    WorkContext joinContext{work, scene.memory};
    auto joined = JoinedMovementSource::buildRevisable(
        {*left.source, {}}, {*right.source, {}}, links, incoming, {1}, {25, 22}, joinContext);
    require(bool(joined.source), "same native join accepts arbitrary port tables");
    VolumeMovementBuild mixed{SearchSourceStatus::ready,
                              std::make_unique<JoinedMovementSource>(std::move(*joined.source)),
                              {0},
                              *rightGoal,
                              {}};
    const auto composed = solve(mixed, scene.host, work, scene.memory);
    require(
        composed.report.status == SearchStatus::found && composed.path.size() == ports.size()
            && composed.report.cost == route.report.cost,
        "one physical search composes child ports and explicit transfer without another engine");
    mixed.initialState = *rightGoal;
    mixed.goalState = {0};
    const auto composedReverse = solve(mixed, scene.host, work, scene.memory);
    require(composedReverse.report.status == SearchStatus::found
                && composedReverse.report.cost == route.report.cost,
            "reverse transfer keeps its independently declared forward program");
    std::shared_ptr<MovementSource> shared = std::move(source.source);
    auto live = std::make_shared<Host>();
    const MovementChecks checks{1 << 20, 1e-7, 1e-7};
    auto graph = std::make_shared<MovementSearchGraph>(shared, live, checks, SourceRevision{91, 1});
    auto grant = std::make_unique<WorkBudget>(credits);
    IncrementalSearchRegistry registry;
    auto session = registry.create(searchAlgorithms::lpaStar,
                                   graph,
                                   {{0}, {4}, {92, 1}},
                                   {1024, 4096, 1 << 23, 1 << 22, 1024},
                                   *grant,
                                   scene.memory);
    require(bool(session.session), "common LPA* source");
    const auto finish = [&] {
        IncrementalSearchReport report;
        do {
            report = session.session->advance(4);
        } while (report.search.status == SearchStatus::inProgress);
        return report;
    };
    require(finish().search.cost == route.report.cost,
            "repair initial result agrees with physical static path");
    std::array<SearchState, 6> ids{{{0}, {1}, {2}, {3}, {4}, {5}}};
    for (bool blocked : {true, false}) {
        auto nextWorld = std::make_shared<Host>();
        nextWorld->version.revision = live->version.revision + 1;
        if (blocked)
            nextWorld->obstacles.push_back(box({5, -1, -1}, {6, 17, 17}));
        auto next = std::make_shared<MovementSearchGraph>(
            shared, nextWorld, checks, SourceRevision{91, graph->revision().revision + 1});
        WorkBudget producer(credits);
        const auto changes = SearchChangeSetBuilder().states(ids).build(
            graph->revision(), next->revision(), {1024, 1 << 20}, producer, scene.memory);
        require(bool(changes.changes), "complete changed incidences including all canonical ports");
        auto nextGrant = std::make_unique<WorkBudget>(credits);
        require(
            session.session
                ->update(
                    next, *changes.changes, {{0}, {4}, {92, next->revision().revision}}, *nextGrant)
                .accepted(),
            "explicit snapshot repair under stable source IDs");
        graph = next;
        live = nextWorld;
        grant = std::move(nextGrant);
        const auto report = finish();
        require(report.search.status == (blocked ? SearchStatus::noPath : SearchStatus::found),
                "physical closure/reopening repairs five-port path without regenerating source");
        if (!blocked)
            require(report.search.cost == route.report.cost, "same reopened objective");
    }
    scene.host.obstacles.push_back(box({5, -1, -1}, {6, 17, 17}));
    auto blocked = portsSource(scene, ports, work);
    require(solve(blocked, scene.host, work, scene.memory).report.status == SearchStatus::noPath,
            "exact anchors never imply a collision-free movement");
}
void portsResources() {
    Scene scene;
    scene.build();
    const auto ports = portStates();
    const auto baseline = scene.memory.live;
    WorkBudget work(credits);
    auto source = portsSource(scene, ports, work);
    require(source.source && source.statistics.residentBytes == scene.memory.live - baseline,
            "all anchor/config payload charged independently of shared geometry");
    const auto bytes = source.statistics.peakBytes, used = source.statistics.work;
    source.source.reset();
    require(scene.memory.live == baseline, "private anchor storage fully reclaimed");
    for (bool exact : {true, false}) {
        WorkBudget grant(used - (exact ? 0 : 1));
        auto built = portsSource(scene, ports, grant, {bytes, 1 << 20, 1024});
        require(built.status == (exact ? SearchSourceStatus::ready : SearchSourceStatus::workLimit)
                    && bool(built.source) == exact,
                "construction exact work/one short");
    }
    for (bool exact : {true, false}) {
        WorkBudget grant(credits);
        auto built = portsSource(scene, ports, grant, {bytes - (exact ? 0 : 1), 1 << 20, 1024});
        require(built.status
                        == (exact ? SearchSourceStatus::ready : SearchSourceStatus::memoryLimit)
                    && bool(built.source) == exact,
                "construction exact retained bytes/one short");
    }
    require(scene.memory.live == baseline, "failed builds publish no storage");
    scene.memory.refuse = true;
    auto failed = portsSource(scene, ports, work);
    scene.memory.refuse = false;
    require(failed.status == SearchSourceStatus::allocationFailure && !failed.source
                && scene.memory.live == baseline,
            "upstream refusal distinct from configured cap");
    auto fresh = portsSource(scene, ports, work);
    WorkBudget measured(credits);
    WorkContext measuring{measured, scene.memory};
    Collect rows;
    require(fresh.source->incoming({2}, rows, measuring) == SearchSourceStatus::ready
                && !rows.values.empty(),
            "measure full incoming operation under one cumulative grant");
    for (bool exact : {true, false}) {
        WorkBudget grant(measured.used() - (exact ? 0 : 1));
        WorkContext context{grant, scene.memory};
        Collect sink;
        require(fresh.source->incoming({2}, sink, context)
                    == (exact ? SearchSourceStatus::ready : SearchSourceStatus::workLimit),
                "incoming work exact/one short never becomes complete enumeration");
    }
    auto capped = portsSource(scene, ports, work, {1 << 20, 1 << 20, 1});
    WorkContext context{work, scene.memory};
    Collect truncated;
    require(capped.source->expand({0}, truncated, context) == SearchSourceStatus::stateLimit,
            "finite proposal stride refuses overflow rather than silently clipping ports");
    auto scratch = portsSource(scene, ports, work, {1 << 20, 0, 1024});
    Collect none;
    require(scratch.source->expand({0}, none, context) == SearchSourceStatus::memoryLimit,
            "port neighbor ordering uses public scratch cap");
    std::printf("ports resources retained-peak=%zu build-work=%llu incoming-work=%llu\n",
                bytes,
                static_cast<unsigned long long>(used),
                static_cast<unsigned long long>(measured.used()));
}
void portsEpochs() {
    Scene scene;
    scene.build();
    const auto ports = portStates();
    WorkBudget work(credits);
    WorkContext context{work, scene.memory};
    View provider(*scene.volume);
    auto source = buildVolumeMovementSource(provider,
                                            ports,
                                            {0},
                                            {4},
                                            scene.variants,
                                            scene.choices,
                                            {1},
                                            caps,
                                            {25, 14},
                                            work,
                                            scene.memory);
    ++provider.version.revision;
    Collect none;
    require(source.source->incoming({0}, none, context) == SearchSourceStatus::stale
                && none.values.empty(),
            "geometry edit refuses old multi-port incidence");
    auto model = std::make_shared<Model>(scene.model);
    const std::array<MovementChoice, 1> choices{{{model, 100, scene.durations}}};
    auto changing = buildVolumeMovementSource(*scene.volume,
                                              ports,
                                              {0},
                                              {4},
                                              scene.variants,
                                              choices,
                                              {1},
                                              caps,
                                              {25, 15},
                                              work,
                                              scene.memory);
    struct Change final : MovementTransitionSink {
        Model& model;
        unsigned calls{};
        explicit Change(Model& model) : model(model) {}
        bool offer(const MovementTransition&) override {
            ++calls;
            ++model.version.revision;
            return true;
        }
    } change(*model);
    require(changing.source->incoming({0}, change, context) == SearchSourceStatus::stale
                && change.calls == 1
                && changing.source->state({0}, context).status == SearchSourceStatus::stale,
            "mutation during a port predecessor latches before the next row");
    auto recursive = portsSource(scene, ports, work);
    struct Reenter final : MovementTransitionSink {
        MovementSource& source;
        WorkContext& context;
        Reenter(MovementSource& source, WorkContext& context) : source(source), context(context) {}
        bool offer(const MovementTransition&) override {
            static_cast<void>(source.presence({0}, context));
            return true;
        }
    } reenter(*recursive.source, context);
    require(recursive.source->incoming({0}, reenter, context) == SearchSourceStatus::invalid
                && recursive.source->state({4}, context).status == SearchSourceStatus::invalid,
            "ignored recursive port query never resumes a coherent source");
}
} // namespace
int main(int argc, char** argv) {
    try {
        require(argc == 2, "one Volume movement category");
        const std::string_view category = argv[1];
        if (category == "generation")
            generation();
        else if (category == "routes")
            routes();
        else if (category == "availability")
            availability();
        else if (category == "validity")
            validity();
        else if (category == "resources")
            resources();
        else if (category == "ports-values")
            portsValues();
        else if (category == "ports-incidence")
            portsIncidence();
        else if (category == "ports-routes")
            portsRoutes();
        else if (category == "ports-resources")
            portsResources();
        else if (category == "ports-epochs")
            portsEpochs();
        else if (category == "theta-actions")
            thetaActions();
        else if (category == "theta-clearance")
            thetaClearance();
        else if (category == "theta-costs")
            thetaCosts();
        else if (category == "theta-limits")
            thetaLimits();
        else if (category == "lazy-theta-actions")
            thetaActions(true);
        else if (category == "lazy-theta-clearance")
            thetaClearance(searchAlgorithms::lazyThetaStar);
        else if (category == "lazy-theta-costs") {
            thetaCosts(searchAlgorithms::lazyThetaStar);
            lazyPriorities();
        } else if (category == "lazy-theta-limits")
            thetaLimits(searchAlgorithms::lazyThetaStar);
        else
            throw std::runtime_error("unknown category");
        std::printf("volume movement %s: passed\n", argv[1]);
        return 0;
    } catch (const std::exception& e) {
        std::fprintf(stderr, "volume movement: %s\n", e.what());
        return 1;
    }
}
