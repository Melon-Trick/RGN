// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "regional_input.h"
#include <rgn/planning/regional_route.h>
#include <algorithm>
#include <limits>

using namespace rgn;
using namespace rgn_java;
using Status = SearchSourceStatus;

Status rgn_java::regionalSourceStatus(RgnStatus status) noexcept {
    switch (status) {
        case rgnReady:
            return Status::ready;
        case rgnMissingData:
            return Status::missingData;
        case rgnUnsupported:
            return Status::unsupported;
        case rgnInvalid:
            return Status::invalid;
        case rgnWorkLimit:
            return Status::workLimit;
        case rgnMemoryLimit:
            return Status::memoryLimit;
        case rgnStale:
            return Status::stale;
        case rgnAllocationFailure:
            return Status::allocationFailure;
        case rgnNumericRange:
            return Status::numericRange;
        default:
            return Status::callbackFailure;
    }
}

namespace {
bool validRevision(RgnRevision value) noexcept {
    return value.identity && value.revision;
}

RgnRevision wireRevision(SourceRevision value) noexcept {
    return {value.identity, value.revision};
}

RgnRegionalAnchor wireAnchor(const RegionalMovementAnchor& value) noexcept {
    return {wireRevision(value.region), value.local.value};
}

class HostTopology final : public RegionalRouteTopology {
public:
    HostTopology(const RgnRegionalRouteInput& input, RgnRegionalRouteHost host)
        : host_(host), revision_(rgn_java::revision(input.topology)), goal_{input.goal},
          complete_(input.complete != 0), edges_(input.maximumEdgesPerExpansion) {}

    SourceRevision revision() const noexcept override {
        return revision_;
    }
    void publish(SourceRevision value) noexcept {
        revision_ = value;
    }
    Status exhaustionStatus() const noexcept override {
        return complete_ ? Status::ready : Status::missingData;
    }

    SearchEvaluation evaluate(SearchState state, WorkContext& context) override {
        double heuristic = std::numeric_limits<double>::quiet_NaN();
        const auto status = invoke(context.work, host_.evaluate, state.value, &heuristic);
        return {status, state == goal_, heuristic};
    }

    Status expand(SearchState state, SearchTransitionSink& sink, WorkContext& context) override {
        // A fixed E-slot buffer serves every expansion. Initializing E slots
        // prevents stale records from masquerading as freshly written edges.
        // O(E + N) time for N offers, O(E) retained payload, plus host work.
        if (!context.work.consume(edges_.size()))
            return Status::workLimit;
        constexpr auto unset = std::numeric_limits<double>::quiet_NaN();
        std::fill(edges_.begin(), edges_.end(), RgnRegionalRouteEdge{0, 0, unset, 0, 0});
        uint64_t count = std::numeric_limits<uint64_t>::max();
        const auto status =
            invoke(context.work, host_.expand, state.value, edges_.data(), edges_.size(), &count);
        if (status != Status::ready)
            return status;
        if (count == std::numeric_limits<uint64_t>::max())
            return Status::callbackFailure;
        if (count > edges_.size())
            return Status::memoryLimit;
        for (const auto& edge : std::span(edges_).first(count)) {
            if (edge.reserved)
                return Status::invalid;
            if (!sink.offer({{edge.target}, {edge.action}, edge.cost, edge.priority}))
                break;
        }
        return Status::ready;
    }

    RegionalRouteAnchor anchor(SearchState state, WorkContext& context) override {
        RgnRegionalAnchor value{};
        const auto status = invoke(context.work, host_.anchor, state.value, &value);
        if (status != Status::ready)
            return {status, {}};
        return {Status::ready,
                RegionalMovementAnchor{rgn_java::revision(value.region), {value.local}}};
    }

    RegionalRouteLink
    link(SearchState from, SearchState target, SearchAction action, WorkContext& context) override {
        RgnRegionalPort value{};
        value.present = 2;
        const auto status =
            invoke(context.work, host_.port, from.value, target.value, action.value, &value);
        if (status != Status::ready)
            return {status, {}};
        if (value.present > 1 || value.reserved)
            return {Status::invalid, {}};
        if (!value.present)
            return {Status::ready, {}};
        const auto model = makeModel(value.move);
        if (!model.model)
            return {regionalSourceStatus(wire(model.status)), {}};
        return {Status::ready,
                RegionalMovementPort{
                    {value.departure}, {value.arrival}, model.model, value.move.duration}};
    }

private:
    Status invoke(WorkBudget& work, auto callback, auto... arguments) const {
        if (!work.consume(1))
            return Status::workLimit;
        uint64_t used{};
        const auto status = callback(host_.user, arguments..., work.limit() - work.used(), &used);
        return work.consume(used) ? regionalSourceStatus(status) : Status::workLimit;
    }

    const RgnRegionalRouteHost host_;
    SourceRevision revision_;
    const SearchState goal_;
    const bool complete_;
    std::vector<RgnRegionalRouteEdge> edges_;
};
} // namespace

struct RgnRegionalRoute {
    explicit RgnRegionalRoute(const RgnRegionalRouteInput& input, RgnRegionalRouteHost host)
        : topology(input, host), work(input.work), initialRevision(revision(input.topology)),
          body{input.body}, maximumPathBytes(input.maximumPathBytes) {}

    const std::thread::id owner = std::this_thread::get_id();
    HostTopology topology;
    WorkBudget work;
    const SourceRevision initialRevision;
    const MovementBody body;
    const std::size_t maximumPathBytes;
    std::unique_ptr<SearchQuery> query;
    std::vector<SearchPathStep> path;
};

namespace {
RgnStatus accessRoute(const RgnRegionalRoute* route) noexcept {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!route)
        return rgnInvalid;
    return route->owner == std::this_thread::get_id() ? rgnReady : rgnWrongThread;
}

RgnStatus report(const RgnRegionalRoute& route, RgnRegionalRouteReport& output) noexcept {
    const auto value = route.query->report();
    auto status = value.status == SearchStatus::found        ? RgnStatus{rgnReady}
                  : value.status == SearchStatus::inProgress ? RgnStatus{rgnPlanning}
                                                             : wire(value.status);
    if (route.topology.revision() != route.initialRevision)
        status = rgnStale;
    output = {wireRevision(route.initialRevision),
              status == rgnReady ? value.pathSize : 0,
              route.work.used(),
              value.statistics.sourceCalls,
              value.statistics.expansions,
              value.statistics.peakBytes,
              status == rgnReady ? value.cost : 0,
              status,
              0};
    return status;
}

RgnStatus cachePath(RgnRegionalRoute& route, std::size_t count) {
    if (!route.path.empty())
        return rgnReady;
    if (count > route.maximumPathBytes / sizeof(SearchPathStep) || count > route.path.max_size())
        return rgnMemoryLimit;
    // A ready route keeps one bounded O(P) immutable path for P steps.
    // Later step lookups share it and neither rescan nor duplicate the guide.
    std::vector<SearchPathStep> staged(count);
    switch (route.query->copyPath(staged)) {
        case SearchCopyStatus::copied:
            route.path.swap(staged);
            return rgnReady;
        case SearchCopyStatus::workLimit:
            return rgnWorkLimit;
        case SearchCopyStatus::stale:
            return rgnStale;
        case SearchCopyStatus::bufferTooSmall:
            return rgnMemoryLimit;
        case SearchCopyStatus::notReady:
            return rgnAbsent;
    }
    return rgnNativeFailure;
}
} // namespace

RgnStatus rgnRegionalRouteOpen(const RgnRegionalRouteInput* input,
                               const RgnRegionalRouteHost* host,
                               RgnRegionalRoute** handle,
                               RgnRegionalRouteReport* output) {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!handle || !output)
        return rgnInvalid;
    *handle = nullptr;
    *output = {};
    if (!input || !host || !host->evaluate || !host->expand || !host->anchor || !host->port
        || !validRevision(input->topology) || !input->body || input->complete > 1
        || strategyKey(input->strategy).empty())
        return output->status = rgnInvalid;
    if (input->maximumEdgesPerExpansion > input->maximumEdgeBytes / sizeof(RgnRegionalRouteEdge)
        || input->maximumEdgesPerExpansion > std::vector<RgnRegionalRouteEdge>{}.max_size())
        return output->status = rgnMemoryLimit;
    const CallGuard call;
    try {
        auto route = std::make_unique<RgnRegionalRoute>(*input, *host);
        const SearchRegistry registry;
        auto created = registry.create(
            strategyKey(input->strategy),
            route->topology,
            {input->start},
            route->work,
            {input->maximumStates, input->maximumQueuedEntries, input->maximumSearchBytes},
            *std::pmr::new_delete_resource());
        if (!created.query) {
            return output->status = created.status == SearchCreationStatus::allocationFailure
                                        ? rgnAllocationFailure
                                        : rgnNativeFailure;
        }
        route->query = std::move(created.query);
        const auto status = report(*route, *output);
        if (status == rgnPlanning || status == rgnReady)
            *handle = route.release();
        return status;
    } catch (const std::bad_alloc&) {
        return output->status = rgnAllocationFailure;
    } catch (...) {
        return output->status = rgnNativeFailure;
    }
}

RgnStatus rgnRegionalRouteAdvance(RgnRegionalRoute* route,
                                  uint64_t expansions,
                                  RgnRegionalRouteReport* output) {
    if (const auto status = accessRoute(route); status != rgnReady)
        return status;
    if (!output)
        return rgnInvalid;
    const CallGuard call;
    try {
        if (route->topology.revision() == route->initialRevision)
            static_cast<void>(route->query->advance(expansions));
        return report(*route, *output);
    } catch (const std::bad_alloc&) {
        *output = {};
        return output->status = rgnAllocationFailure;
    } catch (...) {
        *output = {};
        return output->status = rgnNativeFailure;
    }
}

RgnStatus rgnRegionalRouteCopy(RgnRegionalRoute* route,
                               RgnSessionPathStep* path,
                               uint64_t capacity,
                               RgnRegionalRouteReport* output) {
    if (const auto status = accessRoute(route); status != rgnReady)
        return status;
    if (!output || (capacity && !path))
        return rgnInvalid;
    if (const auto status = report(*route, *output); status != rgnReady)
        return status == rgnPlanning ? rgnAbsent : status;
    const auto count = output->pathSteps;
    if (count > capacity || count > route->maximumPathBytes / sizeof(RgnSessionPathStep))
        return rgnMemoryLimit;
    const CallGuard call;
    try {
        const auto status = cachePath(*route, count);
        if (status != rgnReady) {
            report(*route, *output);
            return status;
        }
        if (!route->work.consume(count)) {
            report(*route, *output);
            return rgnWorkLimit;
        }
        // O(P) copy, no scratch beyond the cached path. Debit before writing.
        for (std::size_t i = 0; i < count; ++i) {
            const auto& step = route->path[i];
            path[i] = {
                step.state.value, step.action ? step.action->value : 0, step.action ? 1U : 0U, 0};
        }
        return report(*route, *output);
    } catch (const std::bad_alloc&) {
        return rgnAllocationFailure;
    } catch (...) {
        return rgnNativeFailure;
    }
}

RgnStatus rgn_java::regionalRequest(RgnRegionalRoute* route,
                                    uint64_t index,
                                    const RgnRevision* window,
                                    uint64_t maximumLookupBytes,
                                    std::optional<RegionalMovementRequest>& request,
                                    RgnRegionalRouteReport& output,
                                    RegionalDestination* destination) {
    if (const auto status = accessRoute(route); status != rgnReady)
        return status;
    if (const auto status = report(*route, output); status != rgnReady)
        return status == rgnPlanning ? rgnAbsent : status;
    if (!window || !validRevision(*window) || !output.pathSteps
        || index >= (output.pathSteps == 1 ? 1 : output.pathSteps - 1))
        return rgnInvalid;
    const CallGuard call;
    try {
        if (const auto status = cachePath(*route, output.pathSteps); status != rgnReady) {
            report(*route, output);
            return status;
        }
        auto resolved = resolveRegionalStep(route->topology,
                                            route->query->report(),
                                            route->path,
                                            index,
                                            route->body,
                                            revision(*window),
                                            maximumLookupBytes,
                                            route->work,
                                            *std::pmr::new_delete_resource());
        report(*route, output);
        request = std::move(resolved.request);
        if (request && destination)
            *destination = {route->initialRevision.identity, route->path.back().state.value};
        return wire(resolved.status);
    } catch (const std::bad_alloc&) {
        return rgnAllocationFailure;
    } catch (...) {
        return rgnNativeFailure;
    }
}

RgnStatus rgnRegionalRouteResolve(RgnRegionalRoute* route,
                                  uint64_t index,
                                  const RgnRevision* window,
                                  uint64_t maximumLookupBytes,
                                  RgnRegionalRouteStep* step,
                                  RgnRegionalRouteReport* output) {
    if (const auto status = accessRoute(route); status != rgnReady)
        return status;
    if (!step || !output)
        return rgnInvalid;
    *step = {};
    std::optional<RegionalMovementRequest> resolved;
    const auto status =
        regionalRequest(route, index, window, maximumLookupBytes, resolved, *output);
    if (!resolved)
        return status;
    const auto& request = *resolved;
    step->initial = wireAnchor(request.initial);
    step->terminal = wireAnchor(request.terminal);
    step->window = wireRevision(request.revision);
    if (request.port) {
        step->hasPort = 1;
        step->model = wireRevision(request.port->model->revision());
        step->departure = request.port->departure.value;
        step->arrival = request.port->arrival.value;
        step->duration = request.port->duration;
    }
    return rgnReady;
}

RgnStatus rgnRegionalRoutePublishRevision(RgnRegionalRoute* route, const RgnRevision* topology) {
    if (const auto status = accessRoute(route); status != rgnReady)
        return status;
    if (!topology || !validRevision(*topology))
        return rgnInvalid;
    const auto current = route->topology.revision();
    if (topology->identity != current.identity || topology->revision <= current.revision)
        return rgnStale;
    route->topology.publish(revision(*topology));
    std::vector<SearchPathStep>{}.swap(route->path);
    return rgnReady;
}

RgnStatus rgnRegionalRouteDestroy(RgnRegionalRoute* route) {
    if (const auto status = accessRoute(route); status != rgnReady)
        return status;
    const CallGuard call;
    delete route;
    return rgnReady;
}
