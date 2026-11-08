// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "plan.h"
#include <rgn/planning/joined_movement.h>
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

struct VolumeFrame {
    RigidRotation rotation;
    double maximumPositionError, maximumVelocityError;
};

bool validPort(const RgnMixedPort& port) noexcept {
    return valid(port.ground) && port.ground.hasSupport && valid(port.volume)
           && !port.volume.hasSupport && std::isfinite(port.transfer.duration)
           && port.transfer.duration > 0 && port.transfer.duration <= port.transfer.maximumDuration;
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

    const auto takeoff = makeModel(input.departure.transfer);
    if (!takeoff.model)
        return wire(takeoff.status);
    const auto landing = makeModel(input.arrival.transfer);
    if (!landing.model)
        return wire(landing.status);

    std::vector<MovementChoice> groundChoices;
    if (const auto status = buildGroundInputs(plan, ground, triangles, groundMoves, groundChoices);
        status != rgnReady)
        return status;
    VolumeInputs volumeInputs;
    if (const auto status = buildVolumeInputs(
            plan, volume, host.classify, host.user, variants, volumeMoves, volumeInputs);
        status != rgnReady)
        return status;

    enum Anchor : std::size_t {
        initial,
        departure,
        arrival,
        terminal
    };
    const std::array anchors{state(ground.initial),
                             state(input.departure.ground),
                             state(input.arrival.ground),
                             state(ground.terminal)};
    const MovementBody body{ground.body};
    const auto sourceRevision = revision(ground.request);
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
        state(input.departure.volume),
        state(input.arrival.volume),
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

    auto source = std::make_shared<MixedSource>();
    source->ground = std::move(groundSource.source);
    source->volume = std::move(volumeSource.source);
    source->links = {{{{departure}, *airStart, takeoff.model, input.departure.transfer.duration},
                      {*airEnd, {arrival}, landing.model, input.arrival.transfer.duration}}};
    WorkContext context{plan.work, memory};
    auto joined = JoinedMovementSource::build({*source->ground, {}},
                                              {*source->volume,
                                               plan.volume->origin(),
                                               frame.rotation,
                                               frame.maximumPositionError,
                                               frame.maximumVelocityError},
                                              source->links,
                                              body,
                                              sourceRevision,
                                              context);
    if (!joined.source)
        return wire(joined.status);
    source->joined.emplace(std::move(*joined.source));
    std::shared_ptr<MovementSource> graph(source, &*source->joined);
    if (smoothing)
        plan.smoothingTransfers = {takeoff.model, landing.model};

    const SearchState goal{anchors.front() == anchors.back() ? initial : terminal};
    NavigationBuilder builder;
    builder.body(body, plan.world()).source(std::move(graph), {initial}, goal);
    return finishPlanning(
        plan, builder, settings, body, ground.request, ground.initial, ground.terminal);
}
} // namespace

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
        if (frame) {
            // Convert the fixed descriptor once in O(1) time and scratch.
            // The joined source reuses the rotation for every transported state.
            if (!plan->work.consume(1))
                return planReport(*output, *plan, rgnWorkLimit);
            const auto rotation =
                RigidRotation::fromQuaternion(frame->scalar, vector(frame->vector));
            if (!rotation || !std::isfinite(frame->maximumPositionError)
                || !std::isfinite(frame->maximumVelocityError) || frame->maximumPositionError < 0
                || frame->maximumVelocityError < 0)
                return planReport(*output, *plan, rgnInvalid);
            volumeFrame = {*rotation, frame->maximumPositionError, frame->maximumVelocityError};
        }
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
