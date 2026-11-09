// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "navigation_profile.h"
#include <rgn/planning/joined_movement.h>
#include <algorithm>
#include <array>
#include <cmath>

namespace {
using namespace rgn;
using namespace rgn_java;

struct MixedSource {
    std::unique_ptr<GroundMovementSource> ground;
    std::unique_ptr<MovementSource> volume;
    std::array<MovementSourceLink, 2> links;
    std::optional<JoinedMovementSource> joined;
};

struct RevisableMixedSource : MixedSource {
    // Arrival targets Ground (first tag), departure targets Volume.
    const std::array<std::size_t, 2> incoming{1, 0};
};

struct MixedSessionOpening {
    SessionInput input;
    RgnValidatePhase live;
    void* liveUser;
    const RgnProfileSessionOrientation* orientation;
    RgnSessionReport& report;
    RgnMixedSessionPorts& ports;
};

struct VolumeFrame {
    RigidRotation rotation;
    double maximumPositionError, maximumVelocityError;
};

struct MixedPort {
    RgnState ground, volume;
    std::shared_ptr<const MovementModel> model;
    double duration;
};
using MixedPorts = std::array<MixedPort, 2>;

bool validPortStates(RgnState ground, RgnState volume) noexcept {
    return valid(ground) && ground.hasSupport && valid(volume) && !volume.hasSupport;
}

bool validPort(const RgnMixedPort& port) noexcept {
    return validPortStates(port.ground, port.volume) && std::isfinite(port.transfer.duration)
           && port.transfer.duration > 0 && port.transfer.duration <= port.transfer.maximumDuration;
}

RgnStatus readFrame(const RgnMixedFrame* frame, WorkBudget& work, VolumeFrame& result) noexcept {
    if (!frame)
        return rgnReady;
    // Convert the fixed descriptor once in O(1) time and scratch.
    // The joined source reuses the rotation for every transported state.
    if (!work.consume(1))
        return rgnWorkLimit;
    const auto rotation = RigidRotation::fromQuaternion(frame->scalar, vector(frame->vector));
    if (!rotation || !std::isfinite(frame->maximumPositionError)
        || !std::isfinite(frame->maximumVelocityError) || frame->maximumPositionError < 0
        || frame->maximumVelocityError < 0)
        return rgnInvalid;
    result = {*rotation, frame->maximumPositionError, frame->maximumVelocityError};
    return rgnReady;
}

bool withinLimits(RgnGroundInput input,
                  uint64_t triangles,
                  uint64_t groundMoves,
                  uint64_t variants,
                  uint64_t volumeMoves,
                  bool hasFrame) noexcept {
    constexpr auto ports = std::tuple_size_v<decltype(MixedSource::links)>;
    if (variants > input.inputBytes / sizeof(VolumeMovementVariant) || input.movementChoices < ports
        || volumeMoves > input.movementChoices - ports
        || groundMoves > input.movementChoices - ports - volumeMoves)
        return false;
    // O(1) preflight before building spans or allocating. Bound both the wire
    // and the converted payload of the two providers under the same ceiling.
    // Mesh, Volume, child sources and search account for their own allocations.
    auto wireBytes = input.inputBytes;
    const auto reserve = [&wireBytes](uint64_t count, uint64_t size) {
        if (count > wireBytes / size)
            return false;
        wireBytes -= count * size;
        return true;
    };
    if ((hasFrame && !reserve(1, sizeof(RgnMixedFrame))) || !reserve(ports, sizeof(RgnMixedPort))
        || !reserve(triangles, sizeof(RgnTriangle)) || !reserve(groundMoves, sizeof(RgnMove))
        || !reserve(variants, sizeof(RgnVolumeVariant))
        || !reserve(volumeMoves, sizeof(RgnVolumeMove)))
        return false;
    input.inputBytes -= variants * sizeof(VolumeMovementVariant);
    return groundInputWithinLimits(input, triangles, groundMoves + volumeMoves + ports);
}

RgnStatus join(RgnPlan& plan,
               const RgnGroundInput& ground,
               const RgnVolumeRegionInput& volume,
               const VolumeFrame& frame,
               const MixedPorts& ports,
               std::span<const MovementChoice> groundChoices,
               const VolumeInputs& volumeInputs,
               bool protectTransfers,
               NavigationBuilder& builder,
               const MixedSessionOpening* session = nullptr) {
    enum Anchor : std::size_t {
        initial,
        departure,
        arrival,
        terminal
    };
    const auto& [leaving, entering] = ports;
    const std::array anchors{state(ground.initial),
                             state(leaving.ground),
                             state(entering.ground),
                             state(ground.terminal)};
    const MovementBody body{ground.body};
    const auto sourceRevision = revision(session ? session->input.source : ground.request);
    auto& memory = *std::pmr::new_delete_resource();
    auto groundSource = buildGroundMovementSource(*plan.mesh,
                                                  plan.world(),
                                                  groundChoices,
                                                  body,
                                                  {ground.edgeSpacing, ground.projectionDistance},
                                                  {ground.sourceStates, ground.sourceBytes},
                                                  sourceRevision,
                                                  plan.work,
                                                  memory,
                                                  anchors);
    if (!groundSource.source)
        return wire(groundSource.status);
    auto volumeSource = buildVolumeMovementSource(
        *plan.volume,
        state(leaving.volume),
        state(entering.volume),
        volumeInputs.variants,
        volumeInputs.choices,
        body,
        {volume.sourceBytes, volume.sourceScratchBytes, volume.proposalsPerState},
        sourceRevision,
        plan.work,
        memory);
    if (!volumeSource.source)
        return wire(volumeSource.status);
    const auto airStart =
        JoinedMovementSource::stateId(MovementSourceSlot::second, volumeSource.initialState);
    const auto airEnd =
        JoinedMovementSource::stateId(MovementSourceSlot::second, volumeSource.goalState);
    if (!airStart || !airEnd)
        return rgnNumericRange;

    std::shared_ptr<RevisableMixedSource> revisable;
    if (session)
        revisable = std::make_shared<RevisableMixedSource>();
    auto source =
        revisable ? std::shared_ptr<MixedSource>{revisable} : std::make_shared<MixedSource>();
    source->ground = std::move(groundSource.source);
    source->volume = std::move(volumeSource.source);
    source->links = {{{{departure}, *airStart, leaving.model, leaving.duration},
                      {*airEnd, {arrival}, entering.model, entering.duration}}};
    WorkContext context{plan.work, memory};
    const MovementSourceView groundView{*source->ground, {}};
    const MovementSourceView volumeView{*source->volume,
                                        plan.volume->origin(),
                                        frame.rotation,
                                        frame.maximumPositionError,
                                        frame.maximumVelocityError};
    auto joined = revisable
                      ? JoinedMovementSource::buildRevisable(groundView,
                                                             volumeView,
                                                             source->links,
                                                             revisable->incoming,
                                                             body,
                                                             sourceRevision,
                                                             context)
                      : JoinedMovementSource::build(
                            groundView, volumeView, source->links, body, sourceRevision, context);
    if (!joined.source)
        return wire(joined.status);
    source->joined.emplace(std::move(*joined.source));
    std::shared_ptr<MovementSource> graph(source, &*source->joined);
    if (protectTransfers)
        plan.smoothingTransfers = {leaving.model, entering.model};

    const SearchState goal{anchors.front() == anchors.back() ? initial : terminal};
    builder.body(body, plan.world()).source(std::move(graph), {initial}, goal);
    if (session)
        session->ports = {
            session->input.source, departure, airStart->value, airEnd->value, arrival};
    return rgnReady;
}

RgnStatus build(RgnPlan& plan,
                const RgnMixedInput& input,
                const VolumeFrame& frame,
                const RgnMixedHost& host,
                std::span<const RgnTriangle> triangles,
                std::span<const RgnMove> groundMoves,
                std::span<const RgnVolumeVariant> variants,
                std::span<const RgnVolumeMove> volumeMoves,
                const RgnSmoothingSettings* smoothing) {
    const auto& ground = input.ground;
    const auto& volume = input.volume;
    const auto strategy = strategyKey(ground.strategy);
    if (strategy.empty() || !validPort(input.departure) || !validPort(input.arrival)
        || !ground.initial.hasSupport || !ground.terminal.hasSupport || volume.reserved)
        return rgnInvalid;
    auto settings = groundSettings(plan, ground, strategy);
    if (smoothing) {
        if (const auto status = configureSmoothing(settings, *smoothing, plan.work);
            status != rgnReady)
            return status;
    }

    MixedPorts ports{};
    const std::array inputs{input.departure, input.arrival};
    for (std::size_t index = 0; index < ports.size(); ++index) {
        const auto& port = inputs[index];
        auto model = makeModel(port.transfer);
        if (!model.model)
            return wire(model.status);
        ports[index] = {port.ground, port.volume, std::move(model.model), port.transfer.duration};
    }
    std::vector<MovementChoice> groundChoices;
    if (const auto status = buildGroundInputs(plan, ground, triangles, groundMoves, groundChoices);
        status != rgnReady)
        return status;
    VolumeInputs volumeInputs;
    if (const auto status = buildVolumeInputs(
            plan, volume, host.classify, host.user, variants, volumeMoves, volumeInputs);
        status != rgnReady)
        return status;
    NavigationBuilder builder;
    if (const auto status = join(plan,
                                 ground,
                                 volume,
                                 frame,
                                 ports,
                                 groundChoices,
                                 volumeInputs,
                                 smoothing != nullptr,
                                 builder);
        status != rgnReady)
        return status;
    return finishPlanning(
        plan, builder, settings, {ground.body}, ground.request, ground.initial, ground.terminal);
}

bool reserveBytes(uint64_t& bytes, uint64_t count, std::size_t size) noexcept {
    if (count > bytes / size || count > PTRDIFF_MAX / size)
        return false;
    bytes -= count * size;
    return true;
}

RgnStatus lookupChoice(std::span<const ResolvedMovement> selected,
                       RgnSteeringKey key,
                       uint64_t& inputBytes,
                       WorkBudget& work,
                       MovementChoice& choice) noexcept {
    if (!key.data || !key.bytes)
        return rgnInvalid;
    if (!reserveBytes(inputBytes, key.bytes, sizeof(char)))
        return rgnMemoryLimit;
    if (!work.consume(key.bytes))
        return rgnWorkLimit;
    const std::string_view name(key.data, key.bytes);
    // R role/port keys and M ordered profile entries: O(R*M*K) worst-case
    // comparison work for K compared bytes, charged before each comparison.
    // Profiles retain no additional index. Only the chosen models are copied.
    for (const auto& value : selected) {
        const auto candidate = value.entry->key();
        if (!work.consume(1) || !work.consume(std::min(candidate.size(), name.size())))
            return rgnWorkLimit;
        if (candidate == name) {
            choice = value.entry->choice();
            return rgnReady;
        }
    }
    return rgnInvalid;
}

RgnStatus selectRole(std::span<const ResolvedMovement> selected,
                     std::span<const RgnSteeringKey> keys,
                     uint64_t& inputBytes,
                     WorkBudget& work,
                     std::vector<MovementChoice>& choices) {
    choices.reserve(keys.size());
    for (const auto key : keys) {
        MovementChoice choice{};
        if (const auto status = lookupChoice(selected, key, inputBytes, work, choice);
            status != rgnReady)
            return status;
        // At most M entries in a role. O(R^2) pointer checks in this role,
        // covered by the same O(R*M) bound and charged before the scan.
        if (!work.consume(choices.size()))
            return rgnWorkLimit;
        if (std::any_of(choices.begin(), choices.end(), [&](const auto& used) {
                return used.model == choice.model;
            }))
            return rgnInvalid;
        choices.push_back(std::move(choice));
    }
    return rgnReady;
}

RgnStatus selectPort(std::span<const ResolvedMovement> selected,
                     const RgnMixedProfilePort& port,
                     uint64_t& inputBytes,
                     WorkBudget& work,
                     MixedPort& result) noexcept {
    if (!validPortStates(port.ground, port.volume) || !std::isfinite(port.duration)
        || port.duration <= 0)
        return rgnInvalid;
    MovementChoice choice{};
    if (const auto status = lookupChoice(selected, port.movement, inputBytes, work, choice);
        status != rgnReady)
        return status;
    if (!work.consume(choice.durations.size()))
        return rgnWorkLimit;
    if (std::find(choice.durations.begin(), choice.durations.end(), port.duration)
        == choice.durations.end())
        return rgnInvalid;
    result = {port.ground, port.volume, std::move(choice.model), port.duration};
    return rgnReady;
}

RgnStatus buildProfile(RgnPlan& plan,
                       const NavigationConfiguration& profile,
                       const RgnGroundInput& ground,
                       const RgnMixedProfileRequest& request,
                       const VolumeFrame& frame,
                       const RgnMixedHost& host,
                       std::span<const RgnTriangle> triangles,
                       std::span<const RgnVolumeVariant> variants,
                       uint64_t inputBytes,
                       MixedSessionOpening* session) {
    std::vector<MovementChoice> groundChoices;
    VolumeInputs volumeInputs;
    const auto selected = profile.movements();
    if (const auto status = selectRole(selected,
                                       {request.groundMovements, request.groundMovementCount},
                                       inputBytes,
                                       plan.work,
                                       groundChoices);
        status != rgnReady)
        return status;
    if (const auto status = selectRole(selected,
                                       {request.volumeMovements, request.volumeMovementCount},
                                       inputBytes,
                                       plan.work,
                                       volumeInputs.choices);
        status != rgnReady)
        return status;
    MixedPorts ports{};
    if (const auto status =
            selectPort(selected, request.departure, inputBytes, plan.work, ports[0]);
        status != rgnReady)
        return status;
    if (const auto status = selectPort(selected, request.arrival, inputBytes, plan.work, ports[1]);
        status != rgnReady)
        return status;

    if (const auto status = buildGroundInputs(plan, ground, triangles, {}, groundChoices);
        status != rgnReady)
        return status;
    if (const auto status = buildVolumeInputs(
            plan, request.volume, host.classify, host.user, variants, {}, volumeInputs);
        status != rgnReady)
        return status;
    NavigationBuilder builder;
    if (const auto status = join(plan,
                                 ground,
                                 request.volume,
                                 frame,
                                 ports,
                                 groundChoices,
                                 volumeInputs,
                                 profile.values().smoothing.has_value(),
                                 builder,
                                 session);
        status != rgnReady)
        return status;
    // The joined source owns the already-authorized models and its copied
    // durations. Keep the navigation profile revision in the plan configuration.
    const auto configuration = profile.withoutMovementSelection();
    if (session) {
        auto snapshot = std::make_shared<HostWorld>(
            RgnGroundHost{nullptr, host.validate, host.user}, ground.world, ground.gravity);
        const auto* orientation = session->orientation;
        return openResolvedSession(plan,
                                   builder,
                                   configuration,
                                   session->input,
                                   std::move(snapshot),
                                   session->live,
                                   session->liveUser,
                                   orientation ? &orientation->live : nullptr,
                                   orientation ? &orientation->snapshot : nullptr);
    }
    return openResolvedPlan(plan,
                            builder,
                            configuration,
                            {ground.body},
                            ground.request,
                            ground.initial,
                            ground.terminal);
}
} // namespace

RgnStatus rgnNavigationProfileOpenMixed(const RgnNavigationProfile* profile,
                                        const RgnMixedProfileRequest* request,
                                        const RgnMixedFrame* frame,
                                        const RgnTriangle* triangles,
                                        uint64_t triangleCount,
                                        const RgnVolumeVariant* variants,
                                        uint64_t variantCount,
                                        const RgnMixedHost* host,
                                        RgnPlan** handle,
                                        RgnPlanReport* output) {
    return rgnNavigationProfileOpenMixedWithOrientation(profile,
                                                        request,
                                                        frame,
                                                        triangles,
                                                        triangleCount,
                                                        variants,
                                                        variantCount,
                                                        host,
                                                        nullptr,
                                                        handle,
                                                        output);
}

namespace {
RgnStatus openMixedProfile(const RgnNavigationProfile* profile,
                           const RgnMixedProfileRequest* request,
                           const RgnMixedFrame* frame,
                           const RgnTriangle* triangles,
                           uint64_t triangleCount,
                           const RgnVolumeVariant* variants,
                           uint64_t variantCount,
                           const RgnMixedHost* host,
                           const RgnOrientedFollowingHost* following,
                           RgnPlan** handle,
                           RgnPlanReport* output,
                           MixedSessionOpening* session) {
    const auto accessStatus = access(profile);
    if (accessStatus != rgnReady)
        return refuseProfileOpen(accessStatus, handle, output);
    if (const auto bound = profileFollowingStatus(*profile, following); bound != rgnReady)
        return refuseProfileOpen(bound, handle, output);
    if (session && !profile->value.repair)
        return refuseProfileOpen(rgnUnsupported, handle, output);
    if (!handle || !output || !request || !triangles || !triangleCount || !variants || !variantCount
        || !host || !host->sample || !host->classify || !host->validate || request->ground.reserved
        || request->volume.reserved || !request->ground.initial.hasSupport
        || !request->ground.terminal.hasSupport || !request->groundMovements
        || !request->volumeMovements || !request->groundMovementCount
        || !request->volumeMovementCount
        || !validProfileGroundSpacing(request->groundSource.edgeSpacing,
                                      request->groundSource.projectionDistance))
        return refuseProfileOpen(rgnInvalid, handle, output);
    *handle = nullptr;
    *output = {};
    const auto& configuration = session ? *profile->value.repair : profile->value.configuration;
    auto bytes = request->ground.inputBytes;
    constexpr auto roleBytes = std::max(sizeof(MovementChoice), sizeof(RgnSteeringKey));
    const auto selected = configuration.movements().size();
    if (request->groundMovementCount > selected || request->volumeMovementCount > selected
        || (frame && !reserveBytes(bytes, 1, sizeof(RgnMixedFrame)))
        || (session && !reserveBytes(bytes, 1, sizeof(RevisableMixedSource::incoming)))
        || !reserveBytes(bytes, 2, sizeof(RgnMixedProfilePort))
        || !reserveBytes(bytes, triangleCount, std::max(sizeof(RgnTriangle), sizeof(Triangle)))
        || !reserveBytes(
            bytes, variantCount, std::max(sizeof(RgnVolumeVariant), sizeof(VolumeMovementVariant)))
        || !reserveBytes(bytes, request->groundMovementCount, roleBytes)
        || !reserveBytes(bytes, request->volumeMovementCount, roleBytes))
        return output->status = rgnMemoryLimit;

    const CallGuard call;
    try {
        const auto ground =
            profileGroundInput(request->ground, request->groundSource, configuration);
        auto plan = std::make_unique<RgnPlan>(
            RgnGroundHost{host->sample, session ? nullptr : host->validate, host->user},
            ground,
            &configuration);
        if (following && !session)
            plan->world().configureFollowing(*following);
        if (!plan->work.consume(triangleCount) || !plan->work.consume(variantCount))
            return planReport(*output, *plan, rgnWorkLimit);
        VolumeFrame volumeFrame{{}, ground.positionError, ground.velocityError};
        if (const auto status = readFrame(frame, plan->work, volumeFrame); status != rgnReady)
            return planReport(*output, *plan, status);
        const auto status = buildProfile(*plan,
                                         configuration,
                                         ground,
                                         *request,
                                         volumeFrame,
                                         *host,
                                         {triangles, triangleCount},
                                         {variants, variantCount},
                                         bytes,
                                         session);
        if (session)
            return publishSession(plan, handle, session->report, status);
        planReport(*output, *plan, status);
        if (status == rgnReady || status == rgnPlanning)
            *handle = plan.release();
        return status;
    } catch (const std::bad_alloc&) {
        return output->status = rgnAllocationFailure;
    } catch (...) {
        return output->status = rgnNativeFailure;
    }
}
} // namespace

RgnStatus rgnNavigationProfileOpenMixedWithOrientation(const RgnNavigationProfile* profile,
                                                       const RgnMixedProfileRequest* request,
                                                       const RgnMixedFrame* frame,
                                                       const RgnTriangle* triangles,
                                                       uint64_t triangleCount,
                                                       const RgnVolumeVariant* variants,
                                                       uint64_t variantCount,
                                                       const RgnMixedHost* host,
                                                       const RgnOrientedFollowingHost* following,
                                                       RgnPlan** handle,
                                                       RgnPlanReport* output) {
    return openMixedProfile(profile,
                            request,
                            frame,
                            triangles,
                            triangleCount,
                            variants,
                            variantCount,
                            host,
                            following,
                            handle,
                            output,
                            nullptr);
}

RgnStatus rgnNavigationProfileOpenMixedSession(const RgnNavigationProfile* profile,
                                               const RgnMixedProfileRequest* request,
                                               const RgnSessionRevisions* revisions,
                                               const RgnMixedFrame* frame,
                                               const RgnTriangle* triangles,
                                               uint64_t triangleCount,
                                               const RgnVolumeVariant* variants,
                                               uint64_t variantCount,
                                               const RgnMixedHost* snapshot,
                                               RgnValidatePhase live,
                                               void* liveUser,
                                               const RgnProfileSessionOrientation* following,
                                               RgnPlan** handle,
                                               RgnSessionReport* output,
                                               RgnMixedSessionPorts* ports) {
    if (ports)
        *ports = {};
    if (!request || !revisions || !live || !output || !ports
        || (following && !following->snapshot.sample))
        return refuseSessionOpen(rgnInvalid, handle, output);
    const auto& ground = request->ground;
    const SessionInput input{revisions->source,
                             revisions->graph,
                             ground.request,
                             ground.world,
                             ground.initial,
                             ground.terminal,
                             ground.body,
                             0,
                             0};
    if (!validSessionInput(input))
        return refuseSessionOpen(rgnInvalid, handle, output);
    *output = {};
    RgnMixedSessionPorts opened{};
    MixedSessionOpening session{input, live, liveUser, following, *output, opened};
    const auto status = openMixedProfile(profile,
                                         request,
                                         frame,
                                         triangles,
                                         triangleCount,
                                         variants,
                                         variantCount,
                                         snapshot,
                                         following ? &following->live : nullptr,
                                         handle,
                                         &output->plan,
                                         &session);
    if (handle && *handle)
        *ports = opened;
    return status;
}

RgnStatus rgnMixedPlan(const RgnMixedInput* input,
                       const RgnTriangle* triangles,
                       uint64_t triangleCount,
                       const RgnMove* groundMoves,
                       uint64_t groundMoveCount,
                       const RgnVolumeVariant* variants,
                       uint64_t variantCount,
                       const RgnVolumeMove* volumeMoves,
                       uint64_t volumeMoveCount,
                       const RgnMixedHost* host,
                       RgnPlan** handle,
                       RgnPlanReport* output) {
    return rgnMixedPlanInFrame(input,
                               nullptr,
                               triangles,
                               triangleCount,
                               groundMoves,
                               groundMoveCount,
                               variants,
                               variantCount,
                               volumeMoves,
                               volumeMoveCount,
                               host,
                               handle,
                               output);
}

RgnStatus rgnMixedPlanInFrame(const RgnMixedInput* input,
                              const RgnMixedFrame* frame,
                              const RgnTriangle* triangles,
                              uint64_t triangleCount,
                              const RgnMove* groundMoves,
                              uint64_t groundMoveCount,
                              const RgnVolumeVariant* variants,
                              uint64_t variantCount,
                              const RgnVolumeMove* volumeMoves,
                              uint64_t volumeMoveCount,
                              const RgnMixedHost* host,
                              RgnPlan** handle,
                              RgnPlanReport* output) {
    return rgnMixedPlanWithSmoothing(input,
                                     frame,
                                     triangles,
                                     triangleCount,
                                     groundMoves,
                                     groundMoveCount,
                                     variants,
                                     variantCount,
                                     volumeMoves,
                                     volumeMoveCount,
                                     host,
                                     nullptr,
                                     handle,
                                     output);
}

RgnStatus rgnMixedPlanWithSmoothing(const RgnMixedInput* input,
                                    const RgnMixedFrame* frame,
                                    const RgnTriangle* triangles,
                                    uint64_t triangleCount,
                                    const RgnMove* groundMoves,
                                    uint64_t groundMoveCount,
                                    const RgnVolumeVariant* variants,
                                    uint64_t variantCount,
                                    const RgnVolumeMove* volumeMoves,
                                    uint64_t volumeMoveCount,
                                    const RgnMixedHost* host,
                                    const RgnSmoothingSettings* smoothing,
                                    RgnPlan** handle,
                                    RgnPlanReport* output) {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!handle || !output)
        return rgnInvalid;
    *handle = nullptr;
    *output = {};
    if (!input || !triangles || !triangleCount || !groundMoves || !groundMoveCount || !variants
        || !variantCount || !volumeMoves || !volumeMoveCount || !host || !host->sample
        || !host->classify || !host->validate)
        return output->status = rgnInvalid;
    if (!withinLimits(input->ground,
                      triangleCount,
                      groundMoveCount,
                      variantCount,
                      volumeMoveCount,
                      frame != nullptr))
        return output->status = rgnMemoryLimit;

    const CallGuard call;
    try {
        auto plan = std::make_unique<RgnPlan>(
            RgnGroundHost{host->sample, host->validate, host->user}, input->ground);
        if (!plan->work.consume(triangleCount) || !plan->work.consume(groundMoveCount)
            || !plan->work.consume(variantCount) || !plan->work.consume(volumeMoveCount)
            || !plan->work.consume(std::tuple_size_v<decltype(MixedSource::links)>))
            return planReport(*output, *plan, rgnWorkLimit);
        VolumeFrame volumeFrame{{}, input->ground.positionError, input->ground.velocityError};
        if (const auto status = readFrame(frame, plan->work, volumeFrame); status != rgnReady)
            return planReport(*output, *plan, status);
        const auto status = build(*plan,
                                  *input,
                                  volumeFrame,
                                  *host,
                                  {triangles, triangleCount},
                                  {groundMoves, groundMoveCount},
                                  {variants, variantCount},
                                  {volumeMoves, volumeMoveCount},
                                  smoothing);
        planReport(*output, *plan, status);
        if (status == rgnReady || status == rgnPlanning)
            *handle = plan.release();
        return status;
    } catch (const std::bad_alloc&) {
        return output->status = rgnAllocationFailure;
    } catch (...) {
        return output->status = rgnNativeFailure;
    }
}
