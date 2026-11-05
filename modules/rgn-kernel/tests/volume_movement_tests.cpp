// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/planning/volume_movement.h>
#include <rgn/planning/search_registry.h>
#include <rgn/movement/movement_builder.h>
#include "support/volume_scene.h"
#include "support/tracking_resource.h"
#include "simulation/box_world.h"
#include "simulation/movement_descriptions.h"
#include <array>
#include <algorithm>
#include <cstdio>
#include <deque>
#include <limits>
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
};
Route solve(VolumeMovementBuild& source,
            Host& host,
            WorkBudget& work,
            Memory& memory,
            std::uint64_t slice = 7) {
    require(source.status == SearchSourceStatus::ready && source.source, "source publication");
    MovementSearchSpace space(
        *source.source, host, source.goalState, {1 << 20, 1e-7, 1e-7}, {26, 1});
    SearchRegistry registry;
    auto search = registry.create(searchAlgorithms::aStar,
                                  space,
                                  source.initialState,
                                  work,
                                  {1 << 16, 1 << 18, 1 << 26},
                                  memory);
    require(search.query && search.status == SearchCreationStatus::ready, "common query");
    Route route;
    do {
        route.report = search.query->advance(slice);
    } while (route.report.status == SearchStatus::inProgress);
    route.movements = space.statistics();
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
    explicit Model(std::shared_ptr<const MovementModel> base) : base(std::move(base)) {}
    SourceRevision revision() const noexcept override {
        return version;
    }
    MovementPrediction
    predict(const MovementRequest& r, Vec3 gravity, WorkContext& c) const override {
        return base->predict(r, gravity, c);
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
        else
            throw std::runtime_error("unknown category");
        std::printf("volume movement %s: passed\n", argv[1]);
        return 0;
    } catch (const std::exception& e) {
        std::fprintf(stderr, "volume movement: %s\n", e.what());
        return 1;
    }
}
