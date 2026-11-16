// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "plan.h"
#include "steering_wire.h"
#include "../motion/steering/fixed_wire.h"
#include <rgn/motion/steering_section.h>

rgn_java::steering::SectionWireLayout rgn_java::steering::sectionWireLayout() noexcept {
    return {sizeof(RgnSteeringLaneSection),
            sizeof(RgnSteeringCorridorSection),
            sizeof(RgnSteeringSectionQuery),
            sizeof(RgnSteeringSectionReport)};
}

namespace {
using namespace rgn;
using namespace rgn_java;
using namespace rgn_java::steering_wire;

template <class Resolve>
RgnStatus resolveSection(const RgnSteeringSectionQuery* query,
                         RgnSteeringSectionReport* output,
                         Resolve&& resolve) noexcept {
    if (!output)
        return rgnInvalid;
    *output = {};
    if (!query)
        return reportStatus(SteeringStatus::invalidInput, output->diagnostics.issue);

    // One section and a fixed-size result use O(1) conversion work and stack space.
    // The guide history and physical proof belong to the host, outside this call.
    const SteeringGuideEpoch expected{epoch(query->expected), revision(query->expectedGuide)};
    WorkBudget work(query->work);
    const auto result = resolve(expected, vector(query->position), query->lookAhead, work);
    output->diagnostics.work = work.used();
    if (result.status != SteeringStatus::ready)
        return reportStatus(result.status, output->diagnostics.issue);
    if (!result.preference)
        return rgnNativeFailure;
    const auto& preference = *result.preference;
    const auto composition = preference.composition();
    if (composition.linear != steeringAlgorithms::arrive
        || (preference.normal && preference.normal->strategy != steeringAlgorithms::maintainPlane))
        return rgnNativeFailure;
    output->target = wireTarget(preference.target);
    output->linear = wireBuiltinKey(*composition.linear);
    if (preference.normal) {
        output->normal = wirePlaneCorrection(*preference.normal);
        output->hasNormal = 1;
    }
    output->diagnostics.hasTarget = 1;
    return rgnReady;
}

RgnStatus resolveLane(const RgnSteeringLaneSection* section,
                      const RgnSteeringSectionQuery* query,
                      RgnSteeringSectionReport* output,
                      decltype(followSteeringLane)* resolve) noexcept {
    return resolveSection(
        query,
        output,
        [&](SteeringGuideEpoch expected, Vec3 position, double lookAhead, WorkBudget& work) {
            if (!section)
                return SteeringSectionResult{SteeringStatus::invalidInput, {}};
            const auto frame = frameObservation(section->frame);
            return resolve(
                {{frame, section->minimumOffset, section->maximumOffset}, section->length},
                expected,
                position,
                lookAhead,
                work);
        });
}
} // namespace

extern "C" RgnStatus rgnSteeringFollowLane(const RgnSteeringLaneSection* section,
                                           const RgnSteeringSectionQuery* query,
                                           RgnSteeringSectionReport* output) {
    return resolveLane(section, query, output, followSteeringLane);
}

extern "C" RgnStatus rgnSteeringCenterLane(const RgnSteeringLaneSection* section,
                                           const RgnSteeringSectionQuery* query,
                                           RgnSteeringSectionReport* output) {
    return resolveLane(section, query, output, centerSteeringLane);
}

extern "C" RgnStatus rgnSteeringFollowCorridor(const RgnSteeringCorridorSection* section,
                                               const RgnSteeringSectionQuery* query,
                                               RgnSteeringSectionReport* output) {
    return resolveSection(
        query,
        output,
        [&](SteeringGuideEpoch expected, Vec3 position, double lookAhead, WorkBudget& work) {
            if (!section)
                return SteeringSectionResult{SteeringStatus::invalidInput, {}};
            const auto bounds =
                Aabb::fromCorners(vector(section->bounds.minimum), vector(section->bounds.maximum));
            if (!bounds)
                return SteeringSectionResult{SteeringStatus::invalidInput, {}};
            return followSteeringCorridor({*bounds,
                                           vector(section->target),
                                           epoch(section->epoch),
                                           revision(section->revision)},
                                          expected,
                                          position,
                                          lookAhead,
                                          work);
        });
}
