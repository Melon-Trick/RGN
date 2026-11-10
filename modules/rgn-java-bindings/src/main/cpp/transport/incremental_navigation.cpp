// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "navigation_profile.h"
#include <array>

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

RgnStatus rgn_java::wire(const NavigationSessionBuild& value) noexcept {
    if (value.problem.issue == NavigationIssue::strategy) {
        switch (value.strategy) {
            case IncrementalCreationStatus::unknownStrategy:
                return rgnUnsupported;
            case IncrementalCreationStatus::invalidInput:
                return rgnInvalid;
            case IncrementalCreationStatus::allocationFailure:
                return rgnAllocationFailure;
            case IncrementalCreationStatus::callbackFailure:
                return rgnCallbackFailure;
            default:
                return rgnNativeFailure;
        }
    }
    return value.problem.issue == NavigationIssue::none ? rgnNativeFailure : wire(value.problem);
}

namespace {
RgnRevision wireRevision(SourceRevision value) noexcept {
    return {value.identity, value.revision};
}

bool validRevision(RgnRevision value) noexcept {
    return value.identity && value.revision;
}

RgnStatus reportSession(RgnSessionReport& out, const RgnPlan& plan) noexcept {
    const auto& session = *plan.incremental;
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

RgnStatus completeUpdate(RgnRepairReport& output,
                         RgnPlan& plan,
                         const NavigationSessionUpdate& update,
                         std::unique_ptr<WorkBudget> work,
                         RgnRevision snapshot) noexcept {
    output.updateWork = work->used();
    output.disposition = disposition(update.search.status);
    output.committed = update.committed ? 1U : 0U;
    if (update.committed) {
        plan.incremental->snapshotRevision = snapshot;
        plan.incremental->repairWork = std::move(work);
    }
    reportSession(output.session, plan);
    return wireUpdate(update);
}

RgnStatus build(RgnPlan& plan,
                const RgnGroundInput& input,
                const SessionInput& session,
                std::span<const RgnTriangle> triangles,
                std::span<const RgnMove> moves,
                const RgnGroundHost& snapshot,
                const RgnGroundHost& live,
                NavigationOpenOptions options,
                const NavigationConfiguration* profile,
                const RgnProfileSessionOrientation* orientation) {
    if (profile
        && !allowsRoutingDomain(profile->values().routingDomains, NavigationSourceDomain::ground))
        return rgnUnsupported;
    if (!plan.work.consume(triangles.size()) || !plan.work.consume(moves.size()))
        return rgnWorkLimit;
    std::optional<NavigationSettings> settings;
    if (!profile) {
        settings = groundSettings(plan, input, incrementalStrategyKey(input.strategy));
        if (const auto status = configureOptions(*settings, options, plan.work); status != rgnReady)
            return status;
    }
    std::vector<MovementChoice> choices;
    if (const auto status = buildGroundInputs(
            plan, input, triangles, moves, choices, followingPoseSampler(options));
        status != rgnReady)
        return status;
    auto planning = std::make_shared<HostWorld>(snapshot, input.world, input.gravity);
    // The Ground source pins its sampler after construction. Keep the
    // replaceable snapshot's validator and pose out of that ownership chain.
    auto sampler =
        orientation
            ? std::make_shared<HostWorld>(RgnGroundHost{snapshot.sample, nullptr, snapshot.user},
                                          input.world,
                                          input.gravity)
            : planning;
    auto mesh = std::shared_ptr<GroundMesh>(std::move(plan.mesh));
    NavigationBuilder builder;
    builder.ground(mesh,
                   std::move(sampler),
                   {input.edgeSpacing, input.projectionDistance},
                   {input.sourceStates, input.sourceBytes});
    if (profile)
        return openResolvedSession(plan,
                                   builder,
                                   *profile,
                                   session,
                                   std::move(planning),
                                   live.validate,
                                   live.user,
                                   orientation ? &orientation->live : nullptr,
                                   orientation ? &orientation->snapshot : nullptr);
    builder.movements(choices);
    return finishSession(plan,
                         builder,
                         std::move(*settings),
                         session,
                         std::move(planning),
                         live.validate,
                         live.user,
                         options);
}
} // namespace

bool rgn_java::validSessionInput(const SessionInput& input) noexcept {
    return validRevision(input.source) && validRevision(input.graph) && validRevision(input.world)
           && validRevision(input.request);
}

std::string_view rgn_java::incrementalStrategyKey(uint32_t strategy) noexcept {
    constexpr std::array keys{
        searchAlgorithms::lpaStar, searchAlgorithms::dStarLite, searchAlgorithms::dStar};
    return strategy < keys.size() ? keys[strategy] : std::string_view{};
}

RgnStatus rgn_java::finishSession(RgnPlan& plan,
                                  NavigationBuilder& builder,
                                  NavigationSettings settings,
                                  const SessionInput& input,
                                  std::shared_ptr<HostWorld> planning,
                                  RgnValidatePhase live,
                                  void* liveUser,
                                  NavigationOpenOptions options) {
    settings.incremental =
        NavigationIncrementalResources{input.searchScratchBytes, input.changedStates};
    auto resolved = configuration(settings, input.request, plan.work, options.common);
    if (!resolved.configuration)
        return options.common && options.common->following ? configurationStatus(resolved.status)
                                                           : rgnInvalid;
    return openResolvedSession(plan,
                               builder,
                               *resolved.configuration,
                               input,
                               std::move(planning),
                               live,
                               liveUser,
                               options.oriented ? &options.oriented->live : nullptr);
}

RgnStatus rgn_java::openResolvedSession(RgnPlan& plan,
                                        NavigationBuilder& builder,
                                        const NavigationConfiguration& configuration,
                                        const SessionInput& input,
                                        std::shared_ptr<HostWorld> planning,
                                        RgnValidatePhase live,
                                        void* liveUser,
                                        const RgnOrientedFollowingHost* following,
                                        const RgnSnapshotPoseHost* snapshotPose) {
    if (!configuration.values().incremental)
        return rgnInvalid;
    auto owner = std::make_unique<IncrementalPlan>();
    owner->changedStates = configuration.values().incremental->maximumChangedStates;
    owner->snapshotRevision = input.world;
    owner->live = std::make_shared<HostWorld>(
        RgnGroundHost{nullptr, live, liveUser}, input.world, wire(plan.world().gravity()));
    if (following)
        owner->live->configureFollowing(*following);
    if (snapshotPose) {
        planning->configureSnapshotPose(*snapshotPose);
        owner->needsSnapshotPose = true;
    }
    const IncrementalSearchRegistry registry;
    auto built =
        builder.body({input.body}, owner->live)
            .planning(std::move(planning))
            .configuration(configuration)
            .search(registry)
            .buildSession(state(input.initial),
                          state(input.terminal),
                          {revision(input.source), revision(input.graph), revision(input.request)},
                          plan.work,
                          *std::pmr::new_delete_resource());
    if (!built.session)
        return wire(built);
    owner->session = std::move(built.session);
    plan.incremental = std::move(owner);
    return wire(plan.incremental->session->report());
}

RgnStatus rgn_java::publishSession(std::unique_ptr<RgnPlan>& plan,
                                   RgnPlan** handle,
                                   RgnSessionReport& output,
                                   RgnStatus status) noexcept {
    if (!plan->incremental)
        return planReport(output.plan, *plan, status);
    reportSession(output, *plan);
    if (status == rgnReady || status == rgnPlanning || status == rgnNoPath)
        *handle = plan.release();
    return status;
}

namespace {
RgnStatus openGroundSession(const RgnGroundSessionInput* input,
                            const RgnTriangle* triangles,
                            uint64_t triangleCount,
                            const RgnMove* moves,
                            uint64_t moveCount,
                            const RgnGroundHost* snapshot,
                            const RgnGroundHost* live,
                            NavigationOpenOptions options,
                            RgnPlan** handle,
                            RgnSessionReport* output,
                            const NavigationConfiguration* profile = nullptr,
                            const RgnProfileSessionOrientation* orientation = nullptr) {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!handle || !output)
        return rgnInvalid;
    *handle = nullptr;
    *output = {};
    if (!input || !triangles || !triangleCount || (!profile && (!moves || !moveCount)) || !snapshot
        || !snapshot->sample || !snapshot->validate || !live || !live->validate)
        return output->plan.status = rgnInvalid;
    const auto& ground = input->ground;
    const SessionInput session{input->source,
                               input->graph,
                               ground.request,
                               ground.world,
                               ground.initial,
                               ground.terminal,
                               ground.body,
                               input->searchScratchBytes,
                               input->changedStates};
    if (!validSessionInput(session)
        || (!profile && incrementalStrategyKey(ground.strategy).empty()))
        return output->plan.status = rgnInvalid;
    if (!groundInputWithinLimits(ground, triangleCount, moveCount))
        return output->plan.status = rgnMemoryLimit;
    const CallGuard call;
    try {
        auto plan = std::make_unique<RgnPlan>(*snapshot, ground, profile);
        const auto status = build(*plan,
                                  ground,
                                  session,
                                  {triangles, triangleCount},
                                  {moves, moveCount},
                                  *snapshot,
                                  *live,
                                  options,
                                  profile,
                                  orientation);
        return publishSession(plan, handle, *output, status);
    } catch (const std::bad_alloc&) {
        return output->plan.status = rgnAllocationFailure;
    } catch (...) {
        return output->plan.status = rgnNativeFailure;
    }
}
} // namespace

RgnStatus rgnNavigationProfileOpenGroundSession(const RgnNavigationProfile* profile,
                                                const RgnGroundProfileRequest* request,
                                                const RgnGroundProfileSource* source,
                                                const RgnSessionRevisions* revisions,
                                                const RgnTriangle* triangles,
                                                uint64_t triangleCount,
                                                const RgnGroundHost* snapshot,
                                                const RgnGroundHost* live,
                                                RgnPlan** handle,
                                                RgnSessionReport* output) {
    return rgnNavigationProfileOpenGroundSessionWithOrientation(profile,
                                                                request,
                                                                source,
                                                                revisions,
                                                                triangles,
                                                                triangleCount,
                                                                snapshot,
                                                                live,
                                                                nullptr,
                                                                handle,
                                                                output);
}

RgnStatus rgnNavigationProfileOpenGroundSessionWithOrientation(
    const RgnNavigationProfile* profile,
    const RgnGroundProfileRequest* request,
    const RgnGroundProfileSource* source,
    const RgnSessionRevisions* revisions,
    const RgnTriangle* triangles,
    uint64_t triangleCount,
    const RgnGroundHost* snapshot,
    const RgnGroundHost* live,
    const RgnProfileSessionOrientation* orientation,
    RgnPlan** handle,
    RgnSessionReport* output) {
    if (const auto status = access(profile); status != rgnReady)
        return refuseSessionOpen(status, handle, output);
    if (const auto bound =
            profileFollowingStatus(*profile, orientation ? &orientation->live : nullptr);
        bound != rgnReady)
        return refuseSessionOpen(bound, handle, output);
    if (!profile->value.repair)
        return refuseSessionOpen(rgnUnsupported, handle, output);
    if (!request || request->reserved || !source || !revisions
        || (orientation && !orientation->snapshot.sample)
        || !validProfileGroundSpacing(source->edgeSpacing, source->projectionDistance))
        return refuseSessionOpen(rgnInvalid, handle, output);
    const auto ground = profileGroundInput(*request, *source, *profile->value.repair);
    const RgnGroundSessionInput input{ground, revisions->source, revisions->graph, 0, 0};
    return openGroundSession(&input,
                             triangles,
                             triangleCount,
                             nullptr,
                             0,
                             snapshot,
                             live,
                             {},
                             handle,
                             output,
                             &*profile->value.repair,
                             orientation);
}

RgnStatus rgnGroundSession(const RgnGroundSessionInput* input,
                           const RgnTriangle* triangles,
                           uint64_t triangleCount,
                           const RgnMove* moves,
                           uint64_t moveCount,
                           const RgnGroundHost* snapshot,
                           const RgnGroundHost* live,
                           RgnPlan** handle,
                           RgnSessionReport* output) {
    return openGroundSession(
        input, triangles, triangleCount, moves, moveCount, snapshot, live, nullptr, handle, output);
}

RgnStatus rgnGroundSessionWithSmoothing(const RgnGroundSessionInput* input,
                                        const RgnTriangle* triangles,
                                        uint64_t triangleCount,
                                        const RgnMove* moves,
                                        uint64_t moveCount,
                                        const RgnGroundHost* snapshot,
                                        const RgnGroundHost* live,
                                        const RgnSmoothingSettings* smoothing,
                                        RgnPlan** handle,
                                        RgnSessionReport* output) {
    const RgnNavigationOptions options{smoothing, nullptr};
    return openGroundSession(input,
                             triangles,
                             triangleCount,
                             moves,
                             moveCount,
                             snapshot,
                             live,
                             &options,
                             handle,
                             output);
}

RgnStatus rgnGroundSessionWithOptions(const RgnGroundSessionInput* input,
                                      const RgnTriangle* triangles,
                                      uint64_t triangleCount,
                                      const RgnMove* moves,
                                      uint64_t moveCount,
                                      const RgnGroundHost* snapshot,
                                      const RgnGroundHost* live,
                                      const RgnNavigationOptions* options,
                                      RgnPlan** handle,
                                      RgnSessionReport* output) {
    return openGroundSession(
        input, triangles, triangleCount, moves, moveCount, snapshot, live, options, handle, output);
}

RgnStatus rgnGroundSessionWithOrientedFollowing(const RgnGroundSessionInput* input,
                                                const RgnTriangle* triangles,
                                                uint64_t triangleCount,
                                                const RgnMove* moves,
                                                uint64_t moveCount,
                                                const RgnGroundHost* snapshot,
                                                const RgnGroundHost* live,
                                                const RgnOrientedFollowingOptions* options,
                                                RgnPlan** handle,
                                                RgnSessionReport* output) {
    return openGroundSession(
        input, triangles, triangleCount, moves, moveCount, snapshot, live, options, handle, output);
}

RgnStatus rgnGroundSessionWithAvoidingFollowing(const RgnGroundSessionInput* input,
                                                const RgnTriangle* triangles,
                                                uint64_t triangleCount,
                                                const RgnMove* moves,
                                                uint64_t moveCount,
                                                const RgnGroundHost* snapshot,
                                                const RgnGroundHost* live,
                                                const RgnAvoidingFollowingOptions* options,
                                                RgnPlan** handle,
                                                RgnSessionReport* output) {
    return openGroundSession(
        input, triangles, triangleCount, moves, moveCount, snapshot, live, options, handle, output);
}

RgnStatus rgnSessionReport(RgnPlan* plan, RgnSessionReport* output) {
    const auto status = access(plan);
    if (status != rgnReady)
        return status;
    if (!output || !plan->incremental)
        return rgnInvalid;
    return reportSession(*output, *plan);
}

RgnStatus rgnSessionCanonicalRange(RgnPlan* plan, RgnSessionCanonicalRange* output) {
    if (const auto status = access(plan); status != rgnReady)
        return status;
    if (!output || !plan->incremental)
        return rgnInvalid;
    *output = {};
    const auto report = plan->incremental->session->report();
    if (!report.canonicalStateCount)
        return rgnUnsupported;
    *output = {wireRevision(report.source), *report.canonicalStateCount};
    return rgnReady;
}

RgnStatus rgnGroundSessionPublishWorld(RgnPlan* plan, RgnRevision world) {
    return rgnSessionPublishWorld(plan, world);
}

RgnStatus rgnSessionPublishWorld(RgnPlan* plan, RgnRevision world) {
    const auto status = access(plan);
    if (status != rgnReady)
        return status;
    if (!plan->incremental || !validRevision(world))
        return rgnInvalid;
    return plan->incremental->live->publish(revision(world)) ? rgnReady : rgnStale;
}

RgnStatus rgnGroundSessionRepair(RgnPlan* plan,
                                 const RgnGroundChange* change,
                                 const uint64_t* changed,
                                 uint64_t changedCount,
                                 const RgnGroundHost* snapshot,
                                 RgnRepairReport* output) {
    if (const auto status = access(plan); status != rgnReady)
        return status;
    return rgnSessionRepair(plan,
                            change,
                            changed,
                            changedCount,
                            snapshot ? snapshot->validate : nullptr,
                            snapshot ? snapshot->user : nullptr,
                            output);
}

namespace {
RgnStatus repair(RgnPlan* plan,
                 const RgnSessionChange* change,
                 const uint64_t* changed,
                 uint64_t changedCount,
                 std::optional<SearchState> initial,
                 RgnValidatePhase validate,
                 void* user,
                 RgnRepairReport* output,
                 const RgnSnapshotPoseHost* pose = nullptr) {
    const auto accessStatus = access(plan);
    if (accessStatus != rgnReady)
        return accessStatus;
    if (!plan->incremental || !output)
        return rgnInvalid;
    auto& owner = *plan->incremental;
    *output = {};
    reportSession(output->session, *plan);
    output->disposition = rgnRepairInvalid;
    if (!change || (changedCount && !changed) || !validate || !validRevision(change->source)
        || !validRevision(change->world) || !validRevision(change->fromGraph)
        || !validRevision(change->toGraph) || !validRevision(change->request))
        return rgnInvalid;
    if (revision(change->source) != revision(output->session.source)) {
        output->disposition = rgnRepairRestartRequired;
        return rgnUnsupported;
    }
    if (revision(change->fromGraph) != revision(output->session.graph)
        || change->world.identity != owner.snapshotRevision.identity
        || change->world.revision < owner.snapshotRevision.revision)
        return rgnStale;
    if (owner.needsSnapshotPose && (!pose || !pose->sample))
        return rgnUnsupported;
    if (!owner.needsSnapshotPose && pose)
        return rgnInvalid;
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
        auto planning = std::make_shared<HostWorld>(
            RgnGroundHost{nullptr, validate, user}, change->world, wire(owner.live->gravity()));
        if (pose)
            planning->configureSnapshotPose(*pose);
        const auto request = revision(change->request);
        const auto update =
            initial ? owner.session->update(
                          std::move(planning), *batch.changes, *initial, request, *work)
                    : owner.session->update(std::move(planning), *batch.changes, request, *work);
        return completeUpdate(*output, *plan, update, std::move(work), change->world);
    } catch (const std::bad_alloc&) {
        return rgnAllocationFailure;
    } catch (...) {
        return rgnNativeFailure;
    }
}

template <class Output, class Encode>
RgnStatus copyPath(RgnPlan* plan,
                   Output* steps,
                   uint64_t capacity,
                   uint64_t temporaryBytes,
                   RgnSessionPath* output,
                   Encode encode) {
    const auto status = access(plan);
    if (status != rgnReady)
        return status;
    if (!output || !plan->incremental || (capacity && !steps))
        return rgnInvalid;
    *output = {};
    const auto& owner = *plan->incremental;
    const auto report = owner.session->report();
    if (report.phase != NavigationSessionPhase::ready)
        return rgnAbsent;
    const auto count = report.search.search.pathSize;
    *output = {wireRevision(report.source),
               wireRevision(report.search.graph),
               wireRevision(report.search.search.revision),
               count};
    if (count > capacity || count > temporaryBytes / sizeof(SearchPathStep)
        || count > std::vector<SearchPathStep>().max_size())
        return rgnMemoryLimit;
    const CallGuard call;
    try {
        // O(N) temporary native payload and time to marshal N path steps.
        // The caller's byte cap excludes its own output, and the native copy
        // charges the active planning grant before the C array is touched.
        std::vector<SearchPathStep> path(count);
        switch (owner.session->copyPath(path)) {
            case SearchCopyStatus::copied:
                for (std::size_t index = 0; index < path.size(); ++index)
                    steps[index] = encode(path[index]);
                return rgnReady;
            case SearchCopyStatus::notReady:
                return rgnAbsent;
            case SearchCopyStatus::bufferTooSmall:
                return rgnMemoryLimit;
            case SearchCopyStatus::workLimit:
                return rgnWorkLimit;
            case SearchCopyStatus::stale:
                return rgnStale;
        }
        return rgnNativeFailure;
    } catch (const std::bad_alloc&) {
        return rgnAllocationFailure;
    } catch (...) {
        return rgnNativeFailure;
    }
}

RgnStatus reanchor(RgnPlan* plan,
                   const RgnSessionDeparture* departure,
                   const RgnSessionStoppedDeparture* stopped,
                   RgnRepairReport* output) {
    const auto status = access(plan);
    if (status != rgnReady)
        return status;
    if (!output || !plan->incremental)
        return rgnInvalid;
    *output = {};
    reportSession(output->session, *plan);
    output->disposition = rgnRepairInvalid;
    if (!departure || !validRevision(departure->request))
        return rgnInvalid;
    if (stopped && (!valid(stopped->observation) || stopped->hasConnector > 1 || stopped->reserved))
        return rgnInvalid;
    if (revision(departure->source) != revision(output->session.source)
        || revision(departure->graph) != revision(output->session.graph)
        || revision(departure->fromRequest) != revision(output->session.request))
        return rgnStale;
    const CallGuard call;
    output->disposition = rgnRepairRefused;
    try {
        auto work = std::make_unique<WorkBudget>(departure->work);
        auto& owner = *plan->incremental;
        const auto request = revision(departure->request);
        const SearchState initial{departure->initial};
        const auto update =
            stopped ? owner.session->reanchorFromStop(
                          {observation(stopped->observation),
                           initial,
                           stopped->hasConnector ? std::optional{SearchAction{stopped->connector}}
                                                 : std::nullopt},
                          request,
                          *work)
                    : owner.session->reanchor(initial, request, *work);
        return completeUpdate(*output, *plan, update, std::move(work), owner.snapshotRevision);
    } catch (const std::bad_alloc&) {
        return rgnAllocationFailure;
    } catch (...) {
        return rgnNativeFailure;
    }
}
} // namespace

RgnStatus rgnSessionRepair(RgnPlan* plan,
                           const RgnSessionChange* change,
                           const uint64_t* changed,
                           uint64_t changedCount,
                           RgnValidatePhase validate,
                           void* user,
                           RgnRepairReport* output) {
    return repair(plan, change, changed, changedCount, std::nullopt, validate, user, output);
}

RgnStatus rgnSessionRepairFrom(RgnPlan* plan,
                               const RgnSessionChange* change,
                               uint64_t initial,
                               const uint64_t* changed,
                               uint64_t changedCount,
                               RgnValidatePhase validate,
                               void* user,
                               RgnRepairReport* output) {
    return repair(
        plan, change, changed, changedCount, SearchState{initial}, validate, user, output);
}

RgnStatus rgnSessionRepairWithPose(RgnPlan* plan,
                                   const RgnSessionChange* change,
                                   const uint64_t* initial,
                                   const uint64_t* changed,
                                   uint64_t changedCount,
                                   RgnValidatePhase validate,
                                   void* user,
                                   const RgnSnapshotPoseHost* pose,
                                   RgnRepairReport* output) {
    const auto departure = initial ? std::optional{SearchState{*initial}} : std::nullopt;
    return repair(plan, change, changed, changedCount, departure, validate, user, output, pose);
}

RgnStatus rgnSessionCopyPath(RgnPlan* plan,
                             uint64_t* states,
                             uint64_t capacity,
                             uint64_t temporaryBytes,
                             RgnSessionPath* output) {
    return copyPath(plan, states, capacity, temporaryBytes, output, [](const SearchPathStep& step) {
        return step.state.value;
    });
}

RgnStatus rgnSessionCopyPathSteps(RgnPlan* plan,
                                  RgnSessionPathStep* steps,
                                  uint64_t capacity,
                                  uint64_t temporaryBytes,
                                  RgnSessionPath* output) {
    return copyPath(plan, steps, capacity, temporaryBytes, output, [](const SearchPathStep& step) {
        return RgnSessionPathStep{
            step.state.value, step.action ? step.action->value : 0, step.action ? 1U : 0U, 0};
    });
}

RgnStatus
rgnSessionReanchor(RgnPlan* plan, const RgnSessionDeparture* departure, RgnRepairReport* output) {
    return reanchor(plan, departure, nullptr, output);
}

RgnStatus rgnSessionReanchorFromStop(RgnPlan* plan,
                                     const RgnSessionStoppedDeparture* departure,
                                     RgnRepairReport* output) {
    return reanchor(plan, departure ? &departure->departure : nullptr, departure, output);
}
