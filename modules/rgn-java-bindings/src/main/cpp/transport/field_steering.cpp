// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "plan.h"
#include "steering_wire.h"
#include "../motion/steering/field_wire.h"
#include <rgn/motion/surface_steering.h>

rgn_java::steering::FieldWireLayout rgn_java::steering::fieldWireLayout() noexcept {
    return {sizeof(RgnSteeringFieldObservation),
            sizeof(RgnSteeringSampleReport),
            sizeof(RgnSteeringVectorSample),
            sizeof(RgnSteeringSurfaceSample),
            sizeof(RgnSteeringSurfaceReference),
            sizeof(RgnSteeringTerrainSettings),
            sizeof(RgnSteeringClimbSupport),
            sizeof(RgnRevision)};
}

namespace {
using namespace rgn;
using namespace rgn_java;
using namespace rgn_java::steering_wire;

struct FieldObservationStorage {
    MovementObservation body;
    SteeringGuideEpoch epoch;
    SteeringFieldObservation view() const& noexcept {
        return {body, epoch};
    }
    SteeringFieldObservation view() const&& = delete;
};

std::optional<FieldObservationStorage>
decodeObservation(const RgnSteeringFieldObservation* input) noexcept {
    if (!input || !valid(input->body))
        return {};
    return FieldObservationStorage{observation(input->body),
                                   {epoch(input->epoch), revision(input->field)}};
}

RgnStatus writeSample(const SteeringFieldResult& result, RgnSteeringSampleReport& output) noexcept {
    if (result.status != SteeringStatus::ready)
        return reportStatus(result.status, output.issue);
    if (!result.drive)
        return rgnNativeFailure;
    const auto drive = wireVelocityDrive(*result.drive);
    if (!drive)
        return rgnNativeFailure;
    output.value.drive = *drive;
    output.hasPreference = 1;
    return rgnReady;
}

RgnStatus writeSample(const SteeringSurfaceResult& result,
                      RgnSteeringSampleReport& output) noexcept {
    if (result.status != SteeringStatus::ready)
        return reportStatus(result.status, output.issue);
    if (!result.normal || result.normal->strategy != steeringAlgorithms::maintainPlane)
        return rgnNativeFailure;
    output.value.normal = wirePlaneCorrection(*result.normal);
    output.hasPreference = 1;
    return rgnReady;
}

template <class Resolve>
RgnStatus
resolveSample(uint64_t maximumWork, RgnSteeringSampleReport* output, Resolve&& resolve) noexcept {
    if (!output)
        return rgnInvalid;
    *output = {};
    WorkBudget work(maximumWork);
    // A fixed number of owned observations back native references only during
    // the call. O(1) conversion work and stack space, without heap allocation.
    const auto result = resolve(work);
    output->work = work.used();
    return writeSample(result, *output);
}

template <class Resolve>
RgnStatus resolveVector(const RgnSteeringVectorSample* input,
                        const RgnSteeringFieldObservation* current,
                        uint64_t work,
                        RgnSteeringSampleReport* output,
                        Resolve&& resolve) noexcept {
    return resolveSample(work, output, [&](WorkBudget& credits) -> SteeringFieldResult {
        const auto body = decodeObservation(current);
        const auto sampled = input ? decodeObservation(&input->observed) : std::nullopt;
        if (!body || !sampled || input->hasVelocity > 1 || input->reserved != 0)
            return {SteeringStatus::invalidInput, {}};
        const SteeringVectorSample sample{
            sampled->view(),
            input->hasVelocity ? std::optional{vector(input->velocity)} : std::nullopt};
        return resolve(sample, body->view(), credits);
    });
}

template <class Resolve>
RgnStatus resolveSurface(const RgnSteeringSurfaceReference* input,
                         const RgnSteeringFieldObservation* current,
                         uint64_t work,
                         RgnSteeringSampleReport* output,
                         Resolve&& resolve) noexcept {
    return resolveSample(work, output, [&](WorkBudget& credits) -> SteeringSurfaceResult {
        const auto body = decodeObservation(current);
        const auto sampled = input ? decodeObservation(&input->observed) : std::nullopt;
        if (!body || !sampled || input->hasPlane > 1 || input->reserved != 0)
            return {SteeringStatus::invalidInput, {}};
        const SteeringSurfaceReference sample{
            sampled->view(),
            input->hasPlane
                ? std::optional{SteeringSurfacePlane{vector(input->point), vector(input->normal)}}
                : std::nullopt};
        return resolve(sample, body->view(), credits);
    });
}
} // namespace

extern "C" RgnStatus rgnSteeringFollowVectorField(const RgnSteeringVectorSample* sample,
                                                  const RgnSteeringFieldObservation* current,
                                                  uint64_t work,
                                                  RgnSteeringSampleReport* output) {
    return resolveVector(sample, current, work, output, followVectorField);
}

extern "C" RgnStatus rgnSteeringFollowSurfaceFlow(const RgnSteeringVectorSample* sample,
                                                  const RgnSteeringSurfaceSample* surface,
                                                  const RgnSteeringFieldObservation* current,
                                                  uint64_t work,
                                                  RgnSteeringSampleReport* output) {
    return resolveVector(
        sample,
        current,
        work,
        output,
        [&](const SteeringVectorSample& vectorSample,
            const SteeringFieldObservation& observed,
            WorkBudget& credits) -> SteeringFieldResult {
            const auto support = surface ? decodeObservation(&surface->observed) : std::nullopt;
            if (!support)
                return {SteeringStatus::invalidInput, {}};
            return followSurfaceFlow(vectorSample,
                                     {support->view(), {surface->support}, vector(surface->normal)},
                                     observed,
                                     credits);
        });
}

extern "C" RgnStatus rgnSteeringFollowSurface(const RgnSteeringSurfaceReference* sample,
                                              const RgnSteeringFieldObservation* current,
                                              double signedDistance,
                                              uint64_t work,
                                              RgnSteeringSampleReport* output) {
    return resolveSurface(sample,
                          current,
                          work,
                          output,
                          [&](const SteeringSurfaceReference& plane,
                              const SteeringFieldObservation& observed,
                              WorkBudget& credits) {
                              return followSurface(plane, observed, signedDistance, credits);
                          });
}

extern "C" RgnStatus rgnSteeringFollowTerrain(const RgnSteeringSurfaceReference* sample,
                                              const RgnSteeringFieldObservation* current,
                                              const RgnSteeringTerrainSettings* settings,
                                              uint64_t work,
                                              RgnSteeringSampleReport* output) {
    return resolveSurface(sample,
                          current,
                          work,
                          output,
                          [&](const SteeringSurfaceReference& plane,
                              const SteeringFieldObservation& observed,
                              WorkBudget& credits) -> SteeringSurfaceResult {
                              if (!settings)
                                  return {SteeringStatus::invalidInput, {}};
                              return followTerrain(plane,
                                                   observed,
                                                   {vector(settings->elevationAxis),
                                                    settings->clearance,
                                                    settings->minimumAlignment},
                                                   credits);
                          });
}

extern "C" RgnStatus rgnSteeringClimbDirection(const RgnSteeringVectorSample* sample,
                                               const RgnSteeringClimbSupport* support,
                                               const RgnSteeringFieldObservation* current,
                                               RgnRevision movement,
                                               uint64_t work,
                                               RgnSteeringSampleReport* output) {
    return resolveVector(
        sample,
        current,
        work,
        output,
        [&](const SteeringVectorSample& vectorSample,
            const SteeringFieldObservation& observed,
            WorkBudget& credits) -> SteeringFieldResult {
            const auto body =
                support ? decodeObservation(&support->surface.observed) : std::nullopt;
            if (!body || support->hasMovement > 1 || support->reserved != 0)
                return {SteeringStatus::invalidInput, {}};
            const auto& surface = support->surface;
            return climbDirection(
                vectorSample,
                {{body->view(), {surface.support}, vector(surface.normal)},
                 support->hasMovement ? std::optional{revision(support->movement)} : std::nullopt},
                observed,
                revision(movement),
                credits);
        });
}
