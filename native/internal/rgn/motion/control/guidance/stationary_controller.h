#pragma once

#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/motion/agent/agent_profile.h>
#include <rgn/motion/control/guidance/preparation_support.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/navigation_stationary_ground.h>
#include <rgn/motion/trajectory/motion_plan.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/core/query_options.h>
#include <rgn/planning/incremental/navigation_incremental_routes.h>
#include <rgn/world/geometry/trajectory_constraint.h>

#include <cstddef>
#include <memory>
#include <optional>

namespace rgn::guidance_detail {
/// One fixed-world, action-free spatial proposal. Values and owning handles are
/// captured before terrain callbacks. The two controls are immutable borrowed
/// inputs until configure returns; the support then owns their signal capture.
/// Geometry is nonnull and immutable; no host source/controller is retained.
struct StationaryControllerRequest {
    std::shared_ptr<const TrajectoryConstraint> terrain;
    std::shared_ptr<const StationaryBodies> bodies;
    NavigationStationaryGroundBody mover;
    Vec3 target;
    float clearance, arrivalPrecision;
    MovementControllerSettings controller;
    NavigationIncrementalSettings routing;
    StationaryVisibilityPolicy visibility;
    std::size_t maximumBodies, maximumPairChecks;
    const QueryControl& actorControl;
    const QueryControl& groupControl;
    std::shared_ptr<RetainedMemoryBudget> budget;
};
/// Exclusive private staging, never a published controller. Keep the caller's
/// admitted identifier lease alive until controller destruction. Partial support
/// and plan diagnostics survive refusal/exception; only success authorizes use
/// of controller. Start empty and do not mutate staging from oracle callbacks.
struct StationaryControllerStaging {
    std::shared_ptr<StationaryGuidanceSupport> support;
    MotionPlan plan;
    std::optional<MovementController> controller;
    std::size_t peakBytes{};
    std::size_t expandedNodes{};
};
/// Compose the shared native proposer/fitter and fixed-region controller adapter.
/// The profile is an already admitted independent value, moved into the result.
/// Source verification, permission, prediction-mode trials, collective physical
/// certification and publication stay with the caller. Success leaves support
/// sealed for fitting but NOT in execution phase: the owner opens that phase
/// exactly once after its remaining preparation and before forecast/publication.
/// Foreign exceptions and unsupported compute capabilities propagate. Proposal
/// counters are sealed even on a throwing terrain oracle; no work is refunded.
/// Shared payload/identifier admission retain their existing contracts; the peak
/// is observed at phase boundaries, not a transient/global RSS bound.
[[nodiscard]] PathStatus prepareStationaryController(StationaryControllerRequest,
                                                     NavigationAgentProfile,
                                                     StationaryControllerStaging&);
} // namespace rgn::guidance_detail
