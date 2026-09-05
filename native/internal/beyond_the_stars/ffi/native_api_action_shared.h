#pragma once

#include <beyond_the_stars/ffi/native_api_internal.h>
#include <beyond_the_stars/navigation/pathfinding/core/navigation_domain_route.h>

namespace beyond_the_stars::ffi_detail {

/// One encoding contract for prepared MotionPlan departures and captured active actions.
/// Caller validates the legacy prefix; write optional provenance only if the tail fits.
inline void writeActionInfo(BtsMotionPlanActionInfo& output,
                            const TransitionTraversal& departure,
                            Vec3 takeoff,
                            Vec3 landing) noexcept {
    const auto& constraint = departure.constraint;
    output.transition = departure.transition;
    output.from_provider = departure.fromProvider;
    output.to_provider = departure.toProvider;
    output.action = departure.action.value();
    output.user_data = departure.userData;
    output.path_point_index = static_cast<uint64_t>(departure.pathPointIndex);
    output.traversal_cost = departure.traversalCost;
    output.motion = static_cast<BtsNavigationTransitionMotion>(constraint.motion);
    output.entry_direction = convert(constraint.entryDirection);
    output.exit_direction = convert(constraint.exitDirection);
    output.direction_tolerance_radians = constraint.directionToleranceRadians;
    output.minimum_speed = constraint.minimumSpeed;
    output.maximum_speed = constraint.maximumSpeed;
    output.duration = constraint.duration;
    output.gravity = convert(constraint.gravity);
    output.takeoff = convert(takeoff);
    output.landing = convert(landing);
    output.guide_point_count = static_cast<uint64_t>(constraint.guidePoints.size());
    if (output.struct_size >= sizeof(output)) {
        output.provider_domain =
            departure.providerLink ? departure.providerLink->domain.value() : 0;
        output.provider_source = departure.providerLink ? departure.providerLink->source : 0;
        output.provider_reference = departure.providerLink ? departure.providerLink->reference : 0;
    }
}

} // namespace beyond_the_stars::ffi_detail
