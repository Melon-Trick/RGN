// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "regional_input.h"
#include "declared_input.h"
#include <cmath>

namespace {
using namespace rgn;
using namespace rgn_java;
using Status = SearchSourceStatus;

class LocalSource final : public MovementSource {
    struct Node {
        MovementState state;
        std::size_t firstEdge;
    };
    struct Edge {
        SearchState from, target;
        RgnMove movement;
    };

public:
    LocalSource(SourceRevision revision,
                MovementBody body,
                bool complete,
                std::pmr::memory_resource& memory)
        : revision_(revision), body_(body), complete_(complete), nodes_(&memory), edges_(&memory) {}

    Status copy(std::span<const RgnRegionalLocalNode> nodes,
                std::span<const RgnRegionalLocalEdge> edges,
                WorkBudget& work) {
        if (nodes.empty())
            return Status::invalid;
        if (!work.consume(nodes.size()) || !work.consume(edges.size()))
            return Status::workLimit;
        // N nodes and E edges take O(N+E) time and payload in the shared
        // window quota. No conversion array or per-edge model is retained.
        nodes_.reserve(nodes.size());
        edges_.reserve(edges.size());
        for (const auto& node : nodes) {
            const auto first = edges_.size();
            if (!valid(node.state) || node.firstEdge != first
                || node.edgeCount > edges.size() - first)
                return Status::invalid;
            const SearchState from{nodes_.size()};
            nodes_.push_back({rgn_java::state(node.state), first});
            for (const auto& edge : edges.subspan(first, node.edgeCount)) {
                if (edge.target >= nodes.size() || !std::isfinite(edge.movement.duration)
                    || edge.movement.duration <= 0)
                    return Status::invalid;
                edges_.push_back({from, {edge.target}, edge.movement});
            }
        }
        return edges_.size() == edges.size() ? Status::ready : Status::invalid;
    }

    SourceRevision revision() const noexcept override {
        return revision_;
    }
    Status exhaustionStatus() const noexcept override {
        return complete_ ? Status::ready : Status::missingData;
    }
    MovementNodeResult state(SearchState id, WorkContext& context) override {
        if (!context.work.consume(1))
            return {Status::workLimit, {}};
        if (id.value >= nodes_.size())
            return {Status::invalid, {}};
        return {Status::ready, nodes_[id.value].state};
    }
    MovementLookup describe(SearchAction action, WorkContext& context) override {
        if (!context.work.consume(1))
            return {Status::workLimit, {}};
        if (action.value >= edges_.size())
            return {Status::invalid, {}};
        const auto& edge = edges_[action.value];
        const auto model = makeModel(edge.movement);
        if (!model.model)
            return {regionalSourceStatus(wire(model.status)), {}};
        return {Status::ready,
                MovementTransition{edge.from,
                                   edge.target,
                                   action,
                                   model.model,
                                   {nodes_[edge.from.value].state,
                                    nodes_[edge.target.value].state,
                                    body_,
                                    edge.movement.duration}}};
    }
    Status expand(SearchState from, MovementTransitionSink& sink, WorkContext& context) override {
        if (from.value >= nodes_.size())
            return Status::invalid;
        const auto next = from.value + 1;
        const auto end = next == nodes_.size() ? edges_.size() : nodes_[next].firstEdge;
        // O(out-degree) work, O(1) scratch outside downstream validation.
        // Reconstruct one fixed-size model per offer; describe is O(1).
        for (auto id = nodes_[from.value].firstEdge; id < end; ++id) {
            auto lookup = describe({id}, context);
            if (lookup.status != Status::ready)
                return lookup.status;
            if (!sink.offer(*lookup.transition))
                break;
        }
        return Status::ready;
    }

private:
    const SourceRevision revision_;
    const MovementBody body_;
    const bool complete_;
    std::pmr::vector<Node> nodes_;
    std::pmr::vector<Edge> edges_;
};

class LocalProvider final : public RegionalMovementProvider {
public:
    LocalProvider(RgnRegionalLoad load, void* user, uint64_t transferBytes, MovementBody body)
        : load_(load), user_(user), transferBytes_(transferBytes), body_(body) {}

    RegionalMovementLoad
    load(SourceRevision region, WorkBudget& work, std::pmr::memory_resource& memory) override {
        const RgnRevision requested{region.identity, region.revision};
        RgnRegionalLocalView view{};
        uint64_t used{};
        const auto result =
            load_(user_, &requested, &view, transferBytes_, work.limit() - work.used(), &used);
        if (!work.consume(used))
            return {Status::workLimit, {}};
        if (result != rgnReady)
            return {regionalSourceStatus(result), {}};
        if (revision(view.region) != region)
            return {Status::stale, {}};
        const auto bounds =
            Aabb::fromCorners(vector(view.bounds.minimum), vector(view.bounds.maximum));
        if (!bounds || !view.nodes || (view.edgeCount && !view.edges) || view.complete > 1
            || view.reserved)
            return {Status::invalid, {}};
        auto bytes = transferBytes_;
        if (!chargeBytes(bytes, view.nodeCount, sizeof(RgnRegionalLocalNode))
            || !chargeBytes(bytes, view.edgeCount, sizeof(RgnRegionalLocalEdge)))
            return {Status::memoryLimit, {}};
        auto source =
            std::allocate_shared<LocalSource>(std::pmr::polymorphic_allocator<LocalSource>(&memory),
                                              region,
                                              body_,
                                              view.complete != 0,
                                              memory);
        const auto status =
            source->copy({view.nodes, view.nodeCount}, {view.edges, view.edgeCount}, work);
        if (status != Status::ready)
            return {status, {}};
        return {Status::ready, LoadedMovementRegion{std::move(source), *bounds}};
    }

private:
    const RgnRegionalLoad load_;
    void* const user_;
    const uint64_t transferBytes_;
    const MovementBody body_;
};

} // namespace

RgnGroundInput rgn_java::regionalPlanInput(const RgnRegionalPlanInput& input) noexcept {
    RgnGroundInput result{};
    result.world = input.world;
    result.request = input.window;
    result.gravity = input.gravity;
    result.positionError = input.positionError;
    result.velocityError = input.velocityError;
    result.timeError = input.timeError;
    result.maximumStep = input.maximumStep;
    result.work = input.work;
    result.searchStates = input.searchStates;
    result.queueEntries = input.queueEntries;
    result.searchBytes = input.searchBytes;
    result.pathBytes = input.pathBytes;
    result.checkBytes = input.checkBytes;
    result.sequencePhases = input.sequencePhases;
    result.sequenceScratchBytes = input.sequenceScratchBytes;
    result.sequenceBytes = input.sequenceBytes;
    result.samplingBytes = input.samplingBytes;
    return result;
}
namespace {
RgnStatus refine(RgnRegionalRoute* route,
                 uint64_t index,
                 const RgnRegionalPlanInput* input,
                 RgnRegionalLoad load,
                 RgnRegionalNativeLoad nativeLoad,
                 void* loadUser,
                 const RgnGroundHost* host,
                 RgnRegionalWorld* world,
                 const RgnRegionalStoppedInput* stoppedInput,
                 RgnPlan** output,
                 RgnRegionalPlanReport* report) {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!output || !report)
        return rgnInvalid;
    *output = nullptr;
    *report = {};
    if (!input || (!load && !nativeLoad) || (!world && (!host || !host->validate))
        || input->reserved)
        return report->plan.status = rgnInvalid;
    if (stoppedInput) {
        if (const auto status = access(stoppedInput->previous); status != rgnReady)
            return report->plan.status = status;
        const auto& previous = *stoppedInput->previous;
        if (!previous.regionalDestination || !valid(stoppedInput->observation))
            return report->plan.status = rgnInvalid;
        const auto stopped = previous.execution ? previous.execution->stopped() : std::nullopt;
        if (!stopped)
            return report->plan.status = rgnAuthorityUnresolved;
        if (stopped->body.value != stoppedInput->observation.body)
            return report->plan.status = rgnInvalid;
    }
    if (world) {
        if (world->owner != std::this_thread::get_id())
            return report->plan.status = rgnWrongThread;
        if (world->adapter->revision() != revision(input->world))
            return report->plan.status = rgnStale;
        const auto gravity = world->adapter->gravity();
        if (gravity.x != input->gravity.x || gravity.y != input->gravity.y
            || gravity.z != input->gravity.z)
            return report->plan.status = rgnInvalid;
    }
    const auto strategy = strategyKey(input->strategy);
    auto physical = regionalPlanInput(*input);
    if (strategy.empty())
        return report->plan.status = rgnInvalid;
    std::optional<RegionalMovementRequest> request;
    RegionalDestination destination{};
    const auto resolved = regionalRequest(route,
                                          index,
                                          &input->window,
                                          input->maximumLookupBytes,
                                          request,
                                          report->route,
                                          &destination);
    if (resolved != rgnReady || !request)
        return report->plan.status = resolved == rgnReady ? rgnNativeFailure : resolved;
    physical.body = request->body.value;
    if (!validSequenceInput(physical))
        return report->plan.status = rgnInvalid;
    if (stoppedInput && destination != *stoppedInput->previous->regionalDestination)
        return report->plan.status = rgnInvalid;
    report->finalStep = report->route.pathSteps <= 1 || index == report->route.pathSteps - 2;
    const CallGuard call;
    try {
        std::optional<RegionalStopOrigin> departure;
        if (stoppedInput) {
            std::optional<NavigationStopConnector> connector;
            if (stoppedInput->connector) {
                const auto model = makeModel(*stoppedInput->connector);
                if (!model.model)
                    return report->plan.status = wire(model.status);
                connector.emplace(model.model, stoppedInput->connector->duration);
            }
            departure.emplace(*stoppedInput->previous->execution,
                              observation(stoppedInput->observation),
                              std::move(connector));
        }
        auto plan = world ? std::make_unique<RgnPlan>(world->adapter, physical)
                          : std::make_unique<RgnPlan>(*host, physical);
        auto& memory = *std::pmr::new_delete_resource();
        const SearchRegistry search;
        const auto settings = groundSettings(*plan, physical, strategy);
        auto resolvedConfig = configuration(settings, input->window);
        if (!resolvedConfig.configuration)
            return planReport(report->plan, *plan, rgnInvalid);
        plan->regionalDestination = destination;
        NavigationBuilder builder;
        builder.body(request->body, plan->world())
            .configuration(*resolvedConfig.configuration)
            .search(search);
        const auto* origin = departure ? &*departure : nullptr;
        LocalProvider provider(load, loadUser, input->maximumTransferBytes, request->body);
        RegionalMovementStatistics statistics{};
        auto built = nativeLoad ? buildNativeRegionalPlan(builder,
                                                          nativeLoad,
                                                          loadUser,
                                                          *request,
                                                          input->maximumTransferBytes,
                                                          input->maximumLoadBytes,
                                                          plan->work,
                                                          memory,
                                                          statistics,
                                                          origin)
                                : builder.buildRegional(provider,
                                                        *request,
                                                        input->maximumLoadBytes,
                                                        plan->work,
                                                        memory,
                                                        statistics,
                                                        origin);
        report->detailResidentBytes = statistics.residentBytes;
        report->detailPeakBytes = statistics.peakBytes;
        if (!built.plan)
            return planReport(report->plan, *plan, wire(built.problem));
        plan->plan = std::move(built.plan);
        const auto status = planReport(report->plan, *plan, wire(plan->plan->report()));
        if (status == rgnReady || status == rgnPlanning)
            *output = plan.release();
        return status;
    } catch (const std::bad_alloc&) {
        return report->plan.status = rgnAllocationFailure;
    } catch (...) {
        return report->plan.status = rgnNativeFailure;
    }
}
} // namespace

namespace {
RgnStatus settleAttempt(RgnPlan& plan, const NavigationReport& report) noexcept {
    if (report.phase == NavigationPhase::ready) {
        plan.plan = plan.regionalAttempt->takePlan();
        plan.regionalAttempt.reset();
        plan.regionalRepair.reset();
        if (!plan.plan)
            return rgnStale;
    }
    return wire(report);
}
} // namespace

RgnStatus rgn_java::updateRegionalAttempt(RgnPlan& plan, uint64_t expansions) {
    return settleAttempt(plan, plan.regionalAttempt->advance(expansions));
}

RgnStatus rgnRegionalRepairRefine(RgnRegionalRoute* route,
                                  uint64_t index,
                                  const RgnRevision* window,
                                  RgnRegionalLoad load,
                                  RgnRegionalNativeLoad loadGeometry,
                                  void* user,
                                  RgnPlan** output,
                                  RgnRegionalPlanReport* report) {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!output || !report)
        return rgnInvalid;
    *output = nullptr;
    *report = {};
    if (bool(load) == bool(loadGeometry))
        return report->plan.status = rgnInvalid;
    std::optional<RegionalRepairGuide> guide;
    const auto status = regionalRepairGuide(route, index, window, guide, report->route);
    if (!guide)
        return report->plan.status = status;
    const CallGuard call;
    try {
        auto physical = regionalPlanInput(guide->physical);
        physical.request = *window;
        physical.body = guide->body.value;
        auto plan = std::make_unique<RgnPlan>(guide->world, physical);
        plan->regionalWork = guide->work;
        plan->regionalRepair = guide->repair;
        plan->regionalDestination =
            RegionalDestination{report->route.topology.identity, guide->path.back().state.value};
        const SearchRegistry search;
        NavigationBuilder builder;
        builder.body(guide->body, plan->world()).configuration(guide->configuration).search(search);
        RegionalMovementStatistics statistics{};
        LocalProvider provider(load, user, guide->physical.maximumTransferBytes, guide->body);
        auto attempt =
            loadGeometry
                ? refineNativeRegionalAttempt(
                      builder, *guide, index, revision(*window), loadGeometry, user, statistics)
                : builder.refineRegional(
                      *guide->repair,
                      guide->search,
                      guide->path,
                      index,
                      provider,
                      revision(*window),
                      {guide->physical.maximumLookupBytes, guide->physical.maximumLoadBytes},
                      *std::pmr::new_delete_resource(),
                      nullptr,
                      nullptr,
                      &statistics);
        plan->regionalAttempt.emplace(std::move(attempt));
        const auto refined = settleAttempt(*plan, plan->regionalAttempt->report());
        report->route.work = guide->work->used();
        report->detailResidentBytes = statistics.residentBytes;
        report->detailPeakBytes = statistics.peakBytes;
        report->finalStep = guide->path.size() <= 1 || index == guide->path.size() - 2;
        planReport(report->plan, *plan, refined);
        if (refined == rgnReady || refined == rgnPlanning || refined == rgnNoPath)
            *output = plan.release();
        return refined;
    } catch (const std::bad_alloc&) {
        report->route.work = guide->work->used();
        return report->plan.status = rgnAllocationFailure;
    } catch (...) {
        report->route.work = guide->work->used();
        return report->plan.status = rgnNativeFailure;
    }
}

RgnStatus rgnRegionalRouteRefine(RgnRegionalRoute* route,
                                 uint64_t index,
                                 const RgnRegionalPlanInput* input,
                                 RgnRegionalLoad load,
                                 void* loadUser,
                                 const RgnGroundHost* host,
                                 RgnPlan** output,
                                 RgnRegionalPlanReport* report) {
    return refine(
        route, index, input, load, nullptr, loadUser, host, nullptr, nullptr, output, report);
}

RgnStatus rgnRegionalRouteRefineInWorld(RgnRegionalRoute* route,
                                        uint64_t index,
                                        const RgnRegionalPlanInput* input,
                                        RgnRegionalLoad load,
                                        void* loadUser,
                                        RgnRegionalWorld* world,
                                        RgnPlan** output,
                                        RgnRegionalPlanReport* report) {
    return refine(
        route, index, input, load, nullptr, loadUser, nullptr, world, nullptr, output, report);
}

RgnStatus rgnRegionalRouteRefineGeometry(RgnRegionalRoute* route,
                                         uint64_t index,
                                         const RgnRegionalPlanInput* input,
                                         RgnRegionalNativeLoad load,
                                         void* loadUser,
                                         RgnRegionalWorld* world,
                                         RgnPlan** output,
                                         RgnRegionalPlanReport* report) {
    return refine(
        route, index, input, nullptr, load, loadUser, nullptr, world, nullptr, output, report);
}

RgnStatus rgnRegionalRouteRefineFromStop(RgnRegionalRoute* route,
                                         const RgnRegionalPlanInput* input,
                                         RgnRegionalLoad load,
                                         void* loadUser,
                                         RgnRegionalWorld* world,
                                         const RgnRegionalStoppedInput* departure,
                                         RgnPlan** output,
                                         RgnRegionalPlanReport* report) {
    if (!departure)
        return rgnInvalid;
    return refine(
        route, 0, input, load, nullptr, loadUser, nullptr, world, departure, output, report);
}

RgnStatus rgnRegionalRouteRefineGeometryFromStop(RgnRegionalRoute* route,
                                                 const RgnRegionalPlanInput* input,
                                                 RgnRegionalNativeLoad load,
                                                 void* loadUser,
                                                 RgnRegionalWorld* world,
                                                 const RgnRegionalStoppedInput* departure,
                                                 RgnPlan** output,
                                                 RgnRegionalPlanReport* report) {
    if (!departure)
        return rgnInvalid;
    return refine(
        route, 0, input, nullptr, load, loadUser, nullptr, world, departure, output, report);
}

RgnStatus rgnRegionalWorldCreate(const RgnRevision* source,
                                 const RgnVec3* gravity,
                                 const RgnGroundHost* host,
                                 RgnRegionalWorld** output) {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!output)
        return rgnInvalid;
    *output = nullptr;
    if (!source || !source->identity || !source->revision || !gravity || !vector(*gravity).finite()
        || !host || !host->validate)
        return rgnInvalid;
    try {
        auto world = std::make_unique<RgnRegionalWorld>();
        world->adapter = std::make_shared<HostWorld>(*host, *source, *gravity);
        *output = world.release();
        return rgnReady;
    } catch (const std::bad_alloc&) {
        return rgnAllocationFailure;
    } catch (...) {
        return rgnNativeFailure;
    }
}

RgnStatus rgnRegionalWorldDestroy(RgnRegionalWorld* world) {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!world)
        return rgnInvalid;
    if (world->owner != std::this_thread::get_id())
        return rgnWrongThread;
    if (world->adapter.use_count() != 1)
        return rgnAuthorityUnresolved;
    delete world;
    return rgnReady;
}
