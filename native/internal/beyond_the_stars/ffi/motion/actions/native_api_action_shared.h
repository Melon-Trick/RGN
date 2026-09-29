#pragma once

#include <beyond_the_stars/ffi/queries/path_conversion.h>
#include <beyond_the_stars/ffi/world/vector_conversion.h>
#include <beyond_the_stars/native_api.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/core/navigation_domain_route.h>

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <utility>

namespace beyond_the_stars::ffi_detail {

/// Shared envelope fields of connection and captured-action descriptors. Bounds are checked by
/// caller.
template <class Descriptor>
std::optional<NavigationTransitionConstraint> readActionConstraint(const Descriptor& value,
                                                                   std::span<const BtsVec3> guide) {
    NavigationTransitionConstraint result;
    switch (value.motion) {
        case BTS_NAVIGATION_TRANSITION_UNCONSTRAINED:
            result.motion = NavigationTransitionMotion::unconstrained;
            break;
        case BTS_NAVIGATION_TRANSITION_BALLISTIC:
            result.motion = NavigationTransitionMotion::ballistic;
            break;
        case BTS_NAVIGATION_TRANSITION_GUIDED:
            result.motion = NavigationTransitionMotion::guided;
            break;
        default:
            return {};
    }
    result.entryDirection = convert(value.entry_direction);
    result.exitDirection = convert(value.exit_direction);
    result.directionToleranceRadians = value.direction_tolerance_radians;
    result.minimumSpeed = value.minimum_speed;
    result.maximumSpeed = value.maximum_speed;
    result.duration = value.duration;
    result.gravity = convert(value.gravity);
    result.guidePoints.reserve(guide.size());
    for (const auto point : guide)
        result.guidePoints.push_back(convert(point));
    return result.valid() ? std::optional{std::move(result)} : std::nullopt;
}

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
