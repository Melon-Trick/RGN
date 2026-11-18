// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/navigation/navigation.h>
#include <rgn/support/quota_resource.h>
#include "../support/binary_cost.h"
#include "phase_semantics.h"
#include "detail/partial_route.h"
#include <algorithm>
#include <cmath>
#include <vector>

namespace rgn::navigation_detail {
struct Failure {
    NavigationProblem problem;
};
inline void require(bool value, NavigationIssue issue) {
    if (!value)
        throw Failure{{issue}};
}
inline void sourceStatus(SearchSourceStatus status) {
    if (status != SearchSourceStatus::ready)
        throw Failure{{NavigationIssue::source, status}};
}
inline void requireRegionalPhase(const NavigationConfiguration& selection,
                                 const std::shared_ptr<const MovementModel>& model,
                                 double duration,
                                 WorkBudget& work) {
    require(bool(model), NavigationIssue::invalidInput);
    const auto status = checkRegionalMovementSelection(selection, *model, duration, work);
    if (status != SearchSourceStatus::ready) {
        const auto issue = status == SearchSourceStatus::stale       ? NavigationIssue::stale
                           : status == SearchSourceStatus::workLimit ? NavigationIssue::workLimit
                                                                     : NavigationIssue::unsupported;
        throw Failure{{issue, status}};
    }
}
void requireFollowingWorld(const NavigationSettings&,
                           const MovementWorld& current,
                           const MovementWorld* snapshot = nullptr);
inline std::size_t pathTransitions(std::size_t size, const NavigationSettings& settings) {
    require(size > 0, NavigationIssue::path);
    require(size <= settings.maximumPathBytes / sizeof(SearchPathStep),
            NavigationIssue::memoryLimit);
    require(size - 1 <= settings.sequence.maximumPhases, NavigationIssue::memoryLimit);
    return size - 1;
}
inline NavigationProblem movementProblem(MovementStatus status, MovementRefusal refusal) {
    NavigationIssue issue = NavigationIssue::movement;
    switch (status) {
        case MovementStatus::ready:
            issue = NavigationIssue::none;
            break;
        case MovementStatus::invalidSettings:
            issue = NavigationIssue::invalidSettings;
            break;
        case MovementStatus::invalidInput:
            issue = NavigationIssue::invalidInput;
            break;
        case MovementStatus::stale:
            issue = NavigationIssue::stale;
            break;
        case MovementStatus::workLimit:
            issue = NavigationIssue::workLimit;
            break;
        case MovementStatus::memoryLimit:
            issue = NavigationIssue::memoryLimit;
            break;
        case MovementStatus::allocationFailure:
            issue = NavigationIssue::allocationFailure;
            break;
        case MovementStatus::callbackFailure:
            issue = NavigationIssue::callbackFailure;
            break;
        case MovementStatus::unsupported:
            issue = NavigationIssue::unsupported;
            break;
        default:
            break;
    }
    return {issue, SearchSourceStatus::ready, SearchCreationStatus::ready, status, refusal};
}
inline void smoothingFailure(NavigationSmoothing& result, NavigationProblem problem) {
    result.problem = problem;
    auto status = problem.movement;
    if (status == MovementStatus::ready)
        switch (problem.issue) {
            case NavigationIssue::stale:
                status = MovementStatus::stale;
                break;
            case NavigationIssue::workLimit:
                status = MovementStatus::workLimit;
                break;
            case NavigationIssue::memoryLimit:
                status = MovementStatus::memoryLimit;
                break;
            case NavigationIssue::allocationFailure:
                status = MovementStatus::allocationFailure;
                break;
            case NavigationIssue::callbackFailure:
                status = MovementStatus::callbackFailure;
                break;
            case NavigationIssue::invalidSettings:
                status = MovementStatus::invalidSettings;
                break;
            case NavigationIssue::unsupported:
                status = MovementStatus::unsupported;
                break;
            default:
                status = MovementStatus::invalidInput;
                break;
        }
    result.report.status = status;
    result.report.refusal = problem.refusal;
    if (!result.committed) {
        result.report.changed = false;
        result.report.statistics.sequence.residentBytes =
            result.report.statistics.sequence.controlBytes = 0;
    }
}
inline bool requiresFollowingPolicy(const NavigationSettings& settings) noexcept {
    return settings.following
           && (settings.following->oriented || settings.following->selection.avoidance
               || settings.following->useSteeringProgram);
}
inline PathFollowingBuild prepareFollowing(const NavigationConfiguration& configuration,
                                           const MovementSequence& sequence,
                                           const NavigationFollowingInput& input,
                                           MovementWorld& world,
                                           WorkBudget& work,
                                           std::pmr::memory_resource& upstream) {
    const auto& settings = configuration.values();
    if (!settings.following || !settings.steering)
        return {MovementStatus::invalidSettings, {}, {}};
    PathFollowingBuilder builder;
    builder.steering(input.registry, *settings.steering)
        .settings(settings.following->selection)
        .weights(settings.following->weights)
        .permissions(input.permissions)
        .checks(settings.checks);
    if (settings.following->useSteeringProgram) {
        const auto* program = settings.steeringChoice
                                  ? std::get_if<SteeringProgram>(&*settings.steeringChoice)
                                  : nullptr;
        if (!program)
            return {MovementStatus::invalidSettings, {}, {}};
        builder.program(*program).programSource(input.programSource);
    } else if (input.programSource) {
        return {MovementStatus::invalidSettings, {}, {}};
    }
    if (settings.following->oriented) {
        // One capability lookup per adoption, against the same world the
        // execution will use. The planning snapshot never supplies callbacks.
        auto* oriented = dynamic_cast<SteeringFollowingWorld*>(&world);
        if (!oriented)
            return {MovementStatus::unsupported, {}, {}};
        builder.oriented(*oriented, *settings.following->oriented);
    }
    return builder.build(
        sequence, world, input.policy, settings.following->maximumPolicyBytes, work, upstream);
}
inline NavigationFollowingReport followingReport(const NavigationConfiguration& configuration,
                                                 const MovementSequence& sequence,
                                                 const NavigationFollowingInput& input,
                                                 const PathFollowingBuild& result) {
    return {sequence.revision(),
            input.policy,
            input.permissions.revision,
            configuration.provenance().effective,
            result.status,
            result.statistics};
}
inline SmoothingPreparation prepareSmoothing(const NavigationConfiguration& configuration,
                                             const SmoothingRegistry& registry,
                                             const MovementSequence& input,
                                             SmoothingPermissions permissions,
                                             MovementWorld& world,
                                             MovementEndpointQueries* queries,
                                             SourceRevision revision,
                                             WorkBudget& work,
                                             std::pmr::memory_resource& upstream) {
    SmoothingPreparation result;
    const auto& settings = configuration.values();
    if (settings.smoothing)
        result = registry.prepare(input,
                                  permissions,
                                  *settings.smoothing,
                                  world,
                                  queries,
                                  settings.checks,
                                  settings.sequence,
                                  revision,
                                  work,
                                  upstream);
    result.report.configuration = configuration.provenance().effective;
    return result;
}
inline void routeStatus(SearchSourceStatus status) {
    MovementStatus movement;
    switch (status) {
        case SearchSourceStatus::ready:
            return;
        case SearchSourceStatus::missingData:
            movement = MovementStatus::missingData;
            break;
        case SearchSourceStatus::invalid:
            movement = MovementStatus::invalidInput;
            break;
        case SearchSourceStatus::unsupported:
            movement = MovementStatus::unsupported;
            break;
        case SearchSourceStatus::workLimit:
            movement = MovementStatus::workLimit;
            break;
        case SearchSourceStatus::stateLimit:
        case SearchSourceStatus::memoryLimit:
            movement = MovementStatus::memoryLimit;
            break;
        case SearchSourceStatus::stale:
            movement = MovementStatus::stale;
            break;
        case SearchSourceStatus::allocationFailure:
            movement = MovementStatus::allocationFailure;
            break;
        case SearchSourceStatus::callbackFailure:
            movement = MovementStatus::callbackFailure;
            break;
        case SearchSourceStatus::numericRange:
            movement = MovementStatus::numericRange;
            break;
        default:
            movement = MovementStatus::invalidInput;
            break;
    }
    auto problem = movementProblem(movement, MovementRefusal::none);
    problem.source = status;
    throw Failure{problem};
}
inline detail::BinaryCost sequenceRouteScore(const MovementRouteSelection& route,
                                             const MovementSequence& sequence,
                                             MovementWorld& world,
                                             WorkContext& context) {
    // An O(P) read of P validated phases. Score callbacks and wide exact
    // coefficients share the caller's grant and scratch; no phase cache.
    detail::BinaryCost sum(0);
    for (const auto& phase : sequence.phases()) {
        require(bool(phase.model), NavigationIssue::invalidInput);
        const auto score = movementRouteCost(route, phase.candidate, *phase.model, world, context);
        routeStatus(score.status);
        auto next = detail::BinaryCost::sum(sum, score.value, context.memory);
        require(bool(next), NavigationIssue::path);
        sum = std::move(*next);
    }
    return sum;
}
inline void checkSmoothedRoute(const NavigationConfiguration& configuration,
                               const MovementSequence& input,
                               const SmoothingPreparation& prepared,
                               MovementWorld& world,
                               WorkBudget& work,
                               std::pmr::memory_resource& upstream) {
    const auto& route = configuration.values().routePreference;
    if (!route || !prepared.report.changed)
        return;
    require(bool(prepared.sequence), NavigationIssue::invalidInput);
    QuotaResource scratch(configuration.values().sequence.maximumScratchBytes, upstream);
    WorkContext context{work, scratch};
    const auto prior = sequenceRouteScore(*route, input, world, context);
    const auto proposed = sequenceRouteScore(*route, *prepared.sequence, world, context);
    require(!scratch.exhausted(), NavigationIssue::memoryLimit);
    require(!scratch.allocationFailed(), NavigationIssue::allocationFailure);
    if (proposed > prior)
        throw Failure{movementProblem(MovementStatus::refused, MovementRefusal::none)};
}
// P output phases: two O(P) charged epoch scans, O(1) wrapper storage, no
// retained history/registry/grant. Compiler scratch/output and host/allocator
// callback costs are separate. Both scans are reserved BEFORE publication;
// an insufficient grant leaves the old proposal owned and unchanged. Retirement
// callbacks are cooperative, not reversible effects or preemptible operations.
template <class Guard>
NavigationSmoothing smoothPrepared(std::unique_ptr<MovementSequence>& sequence,
                                   MovementSequenceStatistics& statistics,
                                   std::optional<SmoothingReport>& published,
                                   const NavigationConfiguration& configuration,
                                   MovementWorld& world,
                                   const SmoothingRegistry& registry,
                                   SmoothingPermissions permissions,
                                   SourceRevision revision,
                                   WorkBudget& work,
                                   std::pmr::memory_resource& upstream,
                                   Guard&& guard,
                                   bool regional = false) {
    NavigationSmoothing result;
    const auto before = work.used();
    result.report.output = revision;
    result.report.permissions = permissions.revision;
    result.report.configuration = configuration.provenance().effective;
    if (sequence)
        result.report.input = sequence->revision();
    try {
        guard();
        require(bool(sequence), NavigationIssue::invalidInput);
        // Scope preparation and retirement BEFORE the final guard: temporary
        // destruction may cancel/reenter the owner or invalidate host epochs.
        {
            auto prepared = prepareSmoothing(configuration,
                                             registry,
                                             *sequence,
                                             permissions,
                                             world,
                                             nullptr,
                                             revision,
                                             work,
                                             upstream);
            result.report = prepared.report;
            guard();
            if (prepared.report.status != MovementStatus::ready)
                throw Failure{movementProblem(prepared.report.status, prepared.report.refusal)};
            require(bool(prepared.sequence), NavigationIssue::invalidInput);
            const auto epochs = [&](const MovementSequence& value) {
                require(value.sourceRevision() == world.revision(), NavigationIssue::stale);
                for (const auto& phase : value.phases())
                    require(phase.model
                                && phase.model->revision() == phase.candidate.modelRevision(),
                            NavigationIssue::stale);
            };
            const auto count = prepared.sequence->phases().size();
            require(work.consume(count), NavigationIssue::workLimit);
            if (regional && configuration.hasMovements())
                for (const auto& phase : prepared.sequence->phases())
                    requireRegionalPhase(
                        configuration, phase.model, phase.candidate.request().duration, work);
            epochs(*prepared.sequence);
            guard();
            checkSmoothedRoute(configuration, *sequence, prepared, world, work, upstream);
            require(work.consume(count), NavigationIssue::workLimit);
            guard();
            auto old = std::move(sequence);
            sequence = std::move(prepared.sequence);
            statistics = prepared.report.statistics.sequence;
            published = prepared.report;
            result.committed = true;
            old.reset();
            epochs(*sequence);
            guard();
        }
    } catch (Failure failure) {
        smoothingFailure(result, failure.problem);
    } catch (const std::bad_alloc&) {
        smoothingFailure(result, {NavigationIssue::allocationFailure});
    } catch (...) {
        smoothingFailure(result, {NavigationIssue::callbackFailure});
    }
    try {
        guard();
    } catch (Failure failure) {
        smoothingFailure(result, failure.problem);
    } catch (...) {
        smoothingFailure(result, {NavigationIssue::callbackFailure});
    }
    result.work = work.used() - before;
    return result;
}
struct PathPreparation {
    NavigationProblem problem;
    MovementSequenceStatistics statistics{};
    std::size_t peakScratchBytes{};
    std::unique_ptr<MovementSequence> sequence;
    std::optional<double> stopConnectorCost;
};
struct PathOutline {
    SourceRevision revision;
    std::size_t size;
    double cost;
};
inline PathOutline completePath(const SearchReport& report) {
    require(report.status == SearchStatus::found, NavigationIssue::path);
    return {report.revision, report.pathSize, report.cost};
}
// One private preparation kernel for complete static/repaired paths. No search
// engine, persistent query state, callback ownership, new grant or actuation.
// The owner's guard rechecks cancellation/revisions/resources at boundaries;
// a template avoids allocating a type-erased function object for this call.
template <class Descriptions, class Guard>
PathPreparation preparePath(std::span<const SearchPathStep> path,
                            PathOutline search,
                            SearchState start,
                            SearchState goal,
                            Descriptions& space,
                            MovementWorld& world,
                            const MovementSequenceRequest& request,
                            SourceRevision revision,
                            const NavigationSettings& settings,
                            WorkBudget& work,
                            std::pmr::memory_resource& upstream,
                            Guard&& guard,
                            const PreparedMovementPhase* connector = nullptr,
                            const NavigationConfiguration* regionalSelection = nullptr,
                            const NavigationPartialSettings* partial = nullptr) {
    PathPreparation result;
    QuotaResource scratch(settings.sequence.maximumScratchBytes, upstream);
    try {
        guard();
        const auto count = pathTransitions(path.size(), settings);
        require(search.revision == revision && search.size == path.size()
                    && std::isfinite(search.cost) && search.cost >= 0,
                NavigationIssue::path);
        require(path.front().state == start && path.back().state == goal && !path.front().action
                    && path.front().cost == 0,
                NavigationIssue::path);
        const std::size_t connectorCount = connector ? 1 : 0;
        const std::size_t holdCount = partial ? 1 : 0;
        require(connectorCount + holdCount <= settings.sequence.maximumPhases - count,
                NavigationIssue::memoryLimit);
        std::pmr::vector<MovementPhase> phases(&scratch);
        phases.reserve(count + connectorCount + holdCount);
        WorkContext context{work, scratch};
        auto physicalRequest = request;
        if (connector) {
            const auto& link = connector->candidate.request();
            require(link.terminal == request.initial && link.body.value == request.body.value,
                    NavigationIssue::invalidInput);
            require(connector->candidate.sourceRevision() == world.revision()
                        && connector->candidate.modelRevision() == connector->model->revision(),
                    NavigationIssue::stale);
            physicalRequest.initial = link.initial;
            phases.push_back({connector->model, {}, link.duration, link.terminal});
        }
        auto initial = request.initial;
        // A selected actions: O(A) descriptions, O(A) scratch phases; borrowed
        // path/graph/source storage and callback/allocator/preparation costs
        // are separate. No geometry/edge cache or copied search workspace.
        for (std::size_t index = 1; index < path.size(); ++index) {
            require(path[index].action.has_value(), NavigationIssue::invalidInput);
            auto lookup = space.describe(*path[index].action, context);
            guard();
            sourceStatus(lookup.status);
            require(bool(lookup.transition), NavigationIssue::invalidInput);
            const auto& edge = *lookup.transition;
            require(edge.from == path[index - 1].state && edge.target == path[index].state
                        && edge.request.initial == initial
                        && edge.request.body.value == request.body.value,
                    NavigationIssue::invalidInput);
            if (regionalSelection) {
                requireRegionalPhase(*regionalSelection, edge.model, edge.request.duration, work);
                guard();
            }
            phases.push_back({edge.model, {}, edge.request.duration, edge.request.terminal});
            initial = edge.request.terminal;
        }
        require(initial == request.terminal, NavigationIssue::invalidInput);
        if (partial)
            phases.push_back({partial->hold, {}, partial->holdDuration, initial});
        require(!scratch.exhausted(), NavigationIssue::memoryLimit);
        require(!scratch.allocationFailed(), NavigationIssue::allocationFailure);
        auto limits = settings.sequence;
        // Phases coexist with preparation scratch. Subtract their LIVE bytes
        // from the same cap; retained sequence data uses the REAL upstream,
        // never this temporary quota's lifetime. No hidden scratch doubling.
        limits.maximumScratchBytes -= scratch.resident();
        auto prepared = MovementSequenceBuilder()
                            .phases(phases)
                            .checks(settings.checks)
                            .limits(limits)
                            .prepare(physicalRequest, world, nullptr, revision, work, upstream);
        result.statistics = prepared.statistics;
        result.peakScratchBytes =
            std::max(scratch.peak(), scratch.resident() + prepared.statistics.peakScratchBytes);
        guard();
        if (prepared.status != MovementStatus::ready)
            throw Failure{{NavigationIssue::movement,
                           SearchSourceStatus::ready,
                           SearchCreationStatus::ready,
                           prepared.status,
                           prepared.refusal}};
        require(prepared.sequence
                    && prepared.sequence->phases().size() == count + connectorCount + holdCount
                    && (connector || partial || settings.routePreference
                        || prepared.sequence->cost() == search.cost),
                NavigationIssue::path);
        if (connector) {
            const auto& actual = prepared.sequence->phases().front().candidate;
            require(actual.modelRevision() == connector->candidate.modelRevision(),
                    NavigationIssue::stale);
            require(detail::preservesPhaseEvents(connector->candidate, actual)
                        && actual.program().cost == connector->candidate.program().cost,
                    NavigationIssue::path);
            result.stopConnectorCost = actual.program().cost;
        }
        detail::BinaryCost prefix(0);
        // O(A) charged indexed comparisons, O(1) extra scratch. Check EVERY
        // published prefix, not merely the final sum, against prepared actions.
        // Same exact additive objective, rounded once per public prefix.
        // Wide coefficients use this same scratch quota, no relaxed checks.
        for (std::size_t index = 0; index < count; ++index) {
            require(work.consume(1), NavigationIssue::workLimit);
            const auto& phase = prepared.sequence->phases()[index + connectorCount];
            auto cost = phase.candidate.program().cost;
            if (settings.routePreference) {
                const auto score = movementRouteCost(
                    *settings.routePreference, phase.candidate, *phase.model, world, context);
                guard();
                routeStatus(score.status);
                cost = score.value;
            }
            const auto next = detail::BinaryCost::sum(prefix, cost, scratch);
            require(bool(next), NavigationIssue::path);
            prefix = *next;
            require(path[index + 1].cost == prefix.rounded(), NavigationIssue::path);
        }
        require(prefix.rounded() == search.cost, NavigationIssue::path);
        if (partial) {
            const auto& hold = prepared.sequence->phases().back();
            const auto stationary =
                checkStationaryHold(*hold.model, hold.candidate, world, settings.checks, context);
            guard();
            if (stationary != MovementStatus::ready)
                throw Failure{movementProblem(stationary, MovementRefusal::none)};
        }
        require(!scratch.exhausted(), NavigationIssue::memoryLimit);
        require(!scratch.allocationFailed(), NavigationIssue::allocationFailure);
        guard();
        result.sequence = std::move(prepared.sequence);
    } catch (Failure failure) {
        result.problem = failure.problem;
    } catch (const std::bad_alloc&) {
        result.problem.issue = NavigationIssue::allocationFailure;
    } catch (...) {
        result.problem.issue = NavigationIssue::callbackFailure;
    }
    result.peakScratchBytes = std::max(result.peakScratchBytes, scratch.peak());
    if (scratch.exhausted())
        result.problem = {NavigationIssue::memoryLimit};
    else if (scratch.allocationFailed())
        result.problem = {NavigationIssue::allocationFailure};
    if (result.problem.issue != NavigationIssue::none) {
        result.sequence.reset();
        result.stopConnectorCost.reset();
    }
    return result;
}
} // namespace rgn::navigation_detail
