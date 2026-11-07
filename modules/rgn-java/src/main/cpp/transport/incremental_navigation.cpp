// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "plan.h"

using namespace rgn;
using namespace rgn_java;

RgnStatus rgn_java::wire(const NavigationSessionReport& value) noexcept {
    using enum NavigationSessionPhase;
    switch (value.phase) {
        case planning:
            return rgnPlanning;
        case ready:
            return rgnReady;
        case noPath:
            return rgnNoPath;
        case cancelled:
            return rgnRefused;
        case failed:
            if (value.problem.issue == NavigationIssue::search)
                return wire(value.search.search.status);
            if (value.problem.issue == NavigationIssue::none)
                return rgnNativeFailure;
            return wire(value.problem);
    }
    return rgnNativeFailure;
}

namespace {
RgnRevision wireRevision(SourceRevision value) noexcept {
    return {value.identity, value.revision};
}

bool validRevision(RgnRevision value) noexcept {
    return value.identity && value.revision;
}

RgnStatus reportSession(RgnSessionReport& out, const RgnPlan& plan) noexcept {
    const auto& session = *plan.groundSession;
    const auto report = session.session->report();
    out.source = wireRevision(report.source);
    out.graph = wireRevision(report.search.graph);
    out.request = wireRevision(report.search.search.revision);
    out.snapshotWorld = session.snapshotRevision;
    out.liveWorld = wireRevision(session.live->revision());
    out.episode = report.search.episode;
    out.totalSearchWork = report.search.totalWork;
    return planReport(out.plan, plan, wire(report));
}

RgnStatus wireChangeBuild(SearchChangeStatus status) noexcept {
    using enum SearchChangeStatus;
    switch (status) {
        case ready:
            return rgnReady;
        case invalidRevision:
            return rgnInvalid;
        case stateLimit:
        case memoryLimit:
            return rgnMemoryLimit;
        case workLimit:
            return rgnWorkLimit;
        case allocationFailure:
            return rgnAllocationFailure;
        case resourceFailure:
            return rgnNativeFailure;
    }
    return rgnNativeFailure;
}

uint32_t disposition(IncrementalUpdateStatus status) noexcept {
    using enum IncrementalUpdateStatus;
    switch (status) {
        case accepted:
            return rgnRepairAccepted;
        case busy:
            return rgnRepairBusy;
        case terminal:
            return rgnRepairTerminal;
        case invalidUpdate:
            return rgnRepairInvalid;
        case requiresRestart:
            return rgnRepairRestartRequired;
        case refused:
            return rgnRepairRefused;
    }
    return rgnRepairRefused;
}

RgnStatus wireUpdate(const NavigationSessionUpdate& update) noexcept {
    if (update.search.accepted() && update.committed)
        return rgnReady;
    if (update.search.status == IncrementalUpdateStatus::requiresRestart)
        return rgnUnsupported;
    if (update.problem.issue != NavigationIssue::none
        && update.problem.issue != NavigationIssue::search)
        return wire(update.problem);
    const auto status = wire(update.search.problem);
    return status == rgnNativeFailure ? rgnRefused : status;
}

RgnStatus build(RgnPlan& plan,
                const RgnGroundSessionInput& input,
                std::span<const RgnTriangle> triangles,
                std::span<const RgnMove> moves,
                const RgnGroundHost& snapshot,
                const RgnGroundHost& live) {
    if (!plan.work.consume(triangles.size()) || !plan.work.consume(moves.size()))
        return rgnWorkLimit;
    std::vector<MovementChoice> choices;
    if (const auto status = buildGroundInputs(plan, input.ground, triangles, moves, choices);
        status != rgnReady)
        return status;
    auto settings = groundSettings(plan, input.ground, searchAlgorithms::lpaStar);
    settings.incremental =
        NavigationIncrementalResources{input.searchScratchBytes, input.changedStates};
    auto resolved = configuration(settings, input.ground.request);
    if (!resolved.configuration)
        return rgnInvalid;

    auto owner = std::make_unique<GroundSession>();
    owner->changedStates = input.changedStates;
    owner->snapshotRevision = input.ground.world;
    owner->live = std::make_shared<HostWorld>(live, input.ground.world, input.ground.gravity);
    auto planning = std::make_shared<HostWorld>(snapshot, input.ground.world, input.ground.gravity);
    auto mesh = std::shared_ptr<GroundMesh>(std::move(plan.mesh));
    const IncrementalSearchRegistry registry;
    auto built =
        NavigationBuilder()
            .body({input.ground.body}, owner->live)
            .planning(planning)
            .configuration(*resolved.configuration)
            .search(registry)
            .movements(choices)
            .ground(mesh,
                    planning,
                    {input.ground.edgeSpacing, input.ground.projectionDistance},
                    {input.ground.sourceStates, input.ground.sourceBytes})
            .buildSession(
                state(input.ground.initial),
                state(input.ground.terminal),
                {revision(input.source), revision(input.graph), revision(input.ground.request)},
                plan.work,
                *std::pmr::new_delete_resource());
    if (!built.session)
        return wire(built.problem);
    owner->session = std::move(built.session);
    plan.groundSession = std::move(owner);
    return wire(plan.groundSession->session->report());
}
} // namespace

RgnStatus rgnGroundSession(const RgnGroundSessionInput* input,
                           const RgnTriangle* triangles,
                           uint64_t triangleCount,
                           const RgnMove* moves,
                           uint64_t moveCount,
                           const RgnGroundHost* snapshot,
                           const RgnGroundHost* live,
                           RgnPlan** handle,
                           RgnSessionReport* output) {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!handle || !output)
        return rgnInvalid;
    *handle = nullptr;
    *output = {};
    if (!input || !triangles || !triangleCount || !moves || !moveCount || !snapshot
        || !snapshot->sample || !snapshot->validate || !live || !live->validate
        || input->ground.strategy != rgnLpaStar || !validRevision(input->source)
        || !validRevision(input->graph) || !validRevision(input->ground.world)
        || !validRevision(input->ground.request))
        return output->plan.status = rgnInvalid;
    if (!groundInputWithinLimits(input->ground, triangleCount, moveCount))
        return output->plan.status = rgnMemoryLimit;
    const CallGuard call;
    try {
        auto plan = std::make_unique<RgnPlan>(*snapshot, input->ground);
        const auto status =
            build(*plan, *input, {triangles, triangleCount}, {moves, moveCount}, *snapshot, *live);
        if (!plan->groundSession)
            return planReport(output->plan, *plan, status == rgnReady ? rgnNativeFailure : status);
        reportSession(*output, *plan);
        if (status == rgnReady || status == rgnPlanning || status == rgnNoPath)
            *handle = plan.release();
        return status;
    } catch (const std::bad_alloc&) {
        return output->plan.status = rgnAllocationFailure;
    } catch (...) {
        return output->plan.status = rgnNativeFailure;
    }
}

RgnStatus rgnSessionReport(RgnPlan* plan, RgnSessionReport* output) {
    const auto status = access(plan);
    if (status != rgnReady)
        return status;
    if (!output || !plan->groundSession)
        return rgnInvalid;
    return reportSession(*output, *plan);
}

RgnStatus rgnGroundSessionPublishWorld(RgnPlan* plan, RgnRevision world) {
    const auto status = access(plan);
    if (status != rgnReady)
        return status;
    if (!plan->groundSession || !validRevision(world))
        return rgnInvalid;
    return plan->groundSession->live->publish(revision(world)) ? rgnReady : rgnStale;
}

RgnStatus rgnGroundSessionRepair(RgnPlan* plan,
                                 const RgnGroundChange* change,
                                 const uint64_t* changed,
                                 uint64_t changedCount,
                                 const RgnGroundHost* snapshot,
                                 RgnRepairReport* output) {
    const auto accessStatus = access(plan);
    if (accessStatus != rgnReady)
        return accessStatus;
    if (!plan->groundSession || !output)
        return rgnInvalid;
    auto& owner = *plan->groundSession;
    *output = {};
    reportSession(output->session, *plan);
    output->disposition = rgnRepairInvalid;
    if (!change || (changedCount && !changed) || !snapshot || !snapshot->validate
        || !validRevision(change->source) || !validRevision(change->world)
        || !validRevision(change->fromGraph) || !validRevision(change->toGraph)
        || !validRevision(change->request))
        return rgnInvalid;
    if (revision(change->source) != revision(output->session.source)) {
        output->disposition = rgnRepairRestartRequired;
        return rgnUnsupported;
    }
    if (revision(change->fromGraph) != revision(output->session.graph)
        || change->world.identity != owner.snapshotRevision.identity
        || change->world.revision < owner.snapshotRevision.revision)
        return rgnStale;
    output->disposition = rgnRepairRefused;
    if (changedCount > owner.changedStates
        || changedCount > change->inputBytes / sizeof(SearchState))
        return rgnMemoryLimit;
    const CallGuard call;
    try {
        auto work = std::make_unique<WorkBudget>(change->work);
        if (!work->consume(changedCount))
            return rgnWorkLimit;
        output->updateWork = work->used();
        // O(N) conversion time and temporary bytes for N wire IDs. The native
        // batch uses the remaining byte allowance for its own copy and sort.
        std::vector<SearchState> ids;
        ids.reserve(changedCount);
        for (const auto id : std::span<const uint64_t>(changed, changedCount))
            ids.push_back({id});
        auto batch = SearchChangeSetBuilder().states(ids).build(
            revision(change->fromGraph),
            revision(change->toGraph),
            {owner.changedStates, change->inputBytes - changedCount * sizeof(SearchState)},
            *work,
            *std::pmr::new_delete_resource());
        output->updateWork = work->used();
        if (!batch.changes)
            return wireChangeBuild(batch.status);
        auto planning =
            std::make_shared<HostWorld>(*snapshot, change->world, wire(owner.live->gravity()));
        const auto update = owner.session->update(
            std::move(planning), *batch.changes, revision(change->request), *work);
        output->updateWork = work->used();
        output->disposition = disposition(update.search.status);
        output->committed = update.committed ? 1U : 0U;
        if (update.committed) {
            owner.snapshotRevision = change->world;
            owner.repairWork = std::move(work);
        }
        reportSession(output->session, *plan);
        return wireUpdate(update);
    } catch (const std::bad_alloc&) {
        return rgnAllocationFailure;
    } catch (...) {
        return rgnNativeFailure;
    }
}
