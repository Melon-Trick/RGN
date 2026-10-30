#include <rgn/ffi/abi/structure_sizes.h>
#include <rgn/ffi/framework/transport/structure_access.h>
#include <rgn/ffi/motion/motion_conversion.h>
#include <rgn/ffi/queries/policy_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <rgn/motion/agent/agent_profile.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/movement_prediction_mode.h>
#include <rgn/motion/trajectory/motion_plan.h>
#include <rgn/motion/trajectory/navigation_trajectory.h>
#include <rgn/motion/trajectory/smoothing_mode.h>
#include <rgn/motion/trajectory/smoothing_settings.h>
#include <rgn/native_api.h>
#include <rgn/navigation/foundation/navigation_action.h>
#include <rgn/navigation/foundation/navigation_domain.h>

#include <cstddef>
#include <limits>
#include <memory>
#include <optional>
#include <utility>

namespace rgn::ffi_detail {

std::optional<SmoothingSettings>
convertSmoothingSettings(const RgnSmoothingSettings* policy) noexcept {
    if (!policy)
        return std::nullopt;
    SmoothingSettings value{static_cast<SmoothingMode>(policy->mode),
                            policy->maximum_knot_offset,
                            policy->preferred_clearance,
                            policy->curvature_weight,
                            policy->clearance_weight,
                            policy->iterations};
    return value.valid() ? std::optional{value} : std::nullopt;
}

std::optional<NavigationTrajectorySettings>
convertTrajectorySettings(const RgnNavigationTrajectorySettings* settings) noexcept {
    if (!validStructure(settings, trajectorySettingsSize)
        || settings->maximum_samples > std::numeric_limits<std::size_t>::max()
        || settings->maximum_repair_iterations > std::numeric_limits<std::size_t>::max())
        return std::nullopt;
    NavigationTrajectorySettings converted;
    converted.agentRadius = settings->agent_radius;
    converted.tangentScale = settings->tangent_scale;
    converted.maximumChordLength = settings->maximum_chord_length;
    converted.maximumCurveDeviation = settings->maximum_curve_deviation;
    converted.maximumSamples = static_cast<std::size_t>(settings->maximum_samples);
    converted.maximumRepairIterations =
        static_cast<std::size_t>(settings->maximum_repair_iterations);
    return converted.valid() ? std::optional{converted} : std::nullopt;
}

std::optional<NavigationAgentProfile>
convertAgentProfile(const RgnNavigationAgentProfile* profile) {
    if (!validStructure(profile, agentProfileSize)
        || (profile->domain_count != 0 && !profile->domains)
        || (profile->action_count != 0 && !profile->actions)
        || profile->domain_count > std::numeric_limits<std::size_t>::max()
        || profile->action_count > std::numeric_limits<std::size_t>::max())
        return std::nullopt;
    NavigationAgentProfile converted;
    if (profile->domain_count != 0) {
        converted.domains = NavigationDomainSet{};
        const auto domainCount = static_cast<std::size_t>(profile->domain_count);
        for (std::size_t index = 0; index < domainCount; ++index)
            static_cast<void>(
                converted.domains.allow(NavDomain::fromValue(profile->domains[index])));
    }
    const auto actionCount = static_cast<std::size_t>(profile->action_count);
    for (std::size_t index = 0; index < actionCount; ++index)
        static_cast<void>(converted.actions.allow(NavAction::fromValue(profile->actions[index])));
    converted.radius = profile->radius;
    converted.height = profile->height;
    converted.maximumSpeed = profile->maximum_speed;
    converted.maximumAcceleration = profile->maximum_acceleration;
    converted.maximumDeceleration = profile->maximum_deceleration;
    converted.maximumJerk = profile->maximum_jerk;
    converted.maximumTurnRateRadians = profile->maximum_turn_rate_radians;
    converted.moveOnlyInFacingDirection = profile->move_only_in_facing_direction != 0;
    return converted.valid() ? std::optional{std::move(converted)} : std::nullopt;
}

std::optional<MovementControllerSettings>
convertMovementSettings(const RgnMovementControllerSettings* settings) noexcept {
    if (!validStructure(settings, movementSettingsSize))
        return std::nullopt;
    MovementControllerSettings converted;
    converted.waypointTolerance = settings->waypoint_tolerance;
    converted.lookAheadDistance = settings->look_ahead_distance;
    converted.slowdownDistance = settings->slowdown_distance;
    if (hasField(settings,
                 offsetof(RgnMovementControllerSettings, minimum_progress_distance),
                 sizeof(settings->minimum_progress_distance)))
        converted.progress.minimumProgressDistance = settings->minimum_progress_distance;
    if (hasField(settings,
                 offsetof(RgnMovementControllerSettings, stall_timeout_seconds),
                 sizeof(settings->stall_timeout_seconds)))
        converted.progress.stallTimeoutSeconds = settings->stall_timeout_seconds;
    if (hasField(settings,
                 offsetof(RgnMovementControllerSettings, maximum_progress_sample_seconds),
                 sizeof(settings->maximum_progress_sample_seconds)))
        converted.progress.maximumSampleSeconds = settings->maximum_progress_sample_seconds;
    // A missing legacy tail uses native defaults. A present but truncated/invalid policy must
    // fail rather than silently discard caller limits, and nested headers are checked as well.
    if (settings->struct_size > offsetof(RgnMovementControllerSettings, motion_plan)) {
        if (!hasField(settings,
                      offsetof(RgnMovementControllerSettings, motion_plan),
                      offsetof(RgnMotionPlanSettings, smoothing)))
            return std::nullopt;
        const auto& motion = settings->motion_plan;
        if (!validStructure(&motion, offsetof(RgnMotionPlanSettings, smoothing))
            || motion.maximum_steering_refinements > std::numeric_limits<std::size_t>::max()
            || motion.maximum_corridor_triangles > std::numeric_limits<std::size_t>::max())
            return std::nullopt;
        const auto fitting = convertTrajectorySettings(&motion.fitting);
        if (!fitting)
            return std::nullopt;
        converted.motionPlan.fitting = *fitting;
        converted.motionPlan.maximumSteeringRefinements =
            static_cast<std::size_t>(motion.maximum_steering_refinements);
        converted.motionPlan.maximumSurfaceDeviation = motion.maximum_surface_deviation;
        converted.motionPlan.maximumCorridorTriangles =
            static_cast<std::size_t>(motion.maximum_corridor_triangles);
        if (motion.struct_size > offsetof(RgnMotionPlanSettings, smoothing)) {
            if (!hasField(settings,
                          offsetof(RgnMovementControllerSettings, motion_plan),
                          sizeof(RgnMotionPlanSettings))
                || !hasField(
                    &motion, offsetof(RgnMotionPlanSettings, smoothing), sizeof(motion.smoothing)))
                return std::nullopt;
            if (!hasField(
                    &motion, offsetof(RgnMotionPlanSettings, routing), sizeof(motion.routing)))
                return std::nullopt;
            const auto smoothing = convertSmoothingSettings(&motion.smoothing);
            if (!smoothing)
                return std::nullopt;
            converted.motionPlan.smoothing = *smoothing;
            converted.motionPlan.routing = {motion.routing.extra_clearance,
                                            motion.routing.clearance_weight,
                                            motion.routing.slope_weight,
                                            motion.routing.action_weight};
        }
    }
    if (settings->struct_size > offsetof(RgnMovementControllerSettings, custom_smoothing)) {
        if (!hasField(settings,
                      offsetof(RgnMovementControllerSettings, custom_smoothing),
                      sizeof(const RgnSmoothingStrategy*)))
            return std::nullopt;
        if (settings->custom_smoothing)
            converted.motionPlan.smoothing.strategy = settings->custom_smoothing->value;
    }
    if (settings->struct_size > offsetof(RgnMovementControllerSettings, maximum_prediction_steps)) {
        if (!hasField(settings,
                      offsetof(RgnMovementControllerSettings, maximum_prediction_steps),
                      sizeof(settings->maximum_prediction_steps))
            || settings->maximum_prediction_steps > std::numeric_limits<std::size_t>::max())
            return std::nullopt;
        converted.maximumPredictionSteps =
            static_cast<std::size_t>(settings->maximum_prediction_steps);
    }
    if (settings->struct_size > offsetof(RgnMovementControllerSettings, arrival_tolerance)) {
        // Preserve the former complete tail, including its ABI padding. Those
        // bytes are not a mode: old clients need not initialize padding.
        if (settings->struct_size < offsetof(RgnMovementControllerSettings, prediction_mode))
            return std::nullopt;
        converted.arrivalTolerance = settings->arrival_tolerance;
    }
    if (settings->struct_size > offsetof(RgnMovementControllerSettings, prediction_mode)) {
        if (settings->struct_size < sizeof(RgnMovementControllerSettings))
            return std::nullopt;
        converted.predictionMode = static_cast<MovementPredictionMode>(settings->prediction_mode);
    }
    return converted.valid() ? std::optional{converted} : std::nullopt;
}

} // namespace rgn::ffi_detail
