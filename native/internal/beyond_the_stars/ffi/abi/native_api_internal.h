#pragma once

// IWYU pragma: begin_exports
#include <beyond_the_stars/ffi/abi/structure_sizes.h>
#include <beyond_the_stars/ffi/framework/transport/error_boundary.h>
#include <beyond_the_stars/ffi/framework/transport/structure_access.h>

#include <beyond_the_stars/engine/events/navigation_event_stream.h>
#include <beyond_the_stars/engine/navigation_engine.h>
#include <beyond_the_stars/native_api.h>
#include <beyond_the_stars/navigation/foundation/memory/retained_memory_budget.h>
#include <beyond_the_stars/planning/core/i_navigation_provider.h>
#include <beyond_the_stars/planning/core/navigation_planner.h>
#if defined(BEYONDTHESTARS_HAS_GROUND)
    #include <beyond_the_stars/navigation/ground/ground_navigation_provider.h>
#endif
#include <beyond_the_stars/engine/scheduling/navigation_query_scheduler.h>
#include <beyond_the_stars/engine/world/navigation_modifier_system.h>
#include <beyond_the_stars/engine/world/volume_registry.h>
#include <beyond_the_stars/motion/control/movement_controller.h>
#include <beyond_the_stars/motion/trajectory/motion_plan.h>
#include <beyond_the_stars/motion/trajectory/navigation_trajectory.h>
#include <beyond_the_stars/world/volume/volume.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <new>
#include <optional>
#include <string_view>
#include <utility>

// IWYU pragma: end_exports

struct BtsRetainedBudget {
    std::shared_ptr<beyond_the_stars::RetainedMemoryBudget> value;
};

/// Shared read access to a live Volume or a captured provider generation.
struct BtsSpatialQueries {
    std::shared_ptr<const beyond_the_stars::Volume> value;
};

struct BtsSmoothingStrategy {
    std::shared_ptr<const beyond_the_stars::SmoothingStrategy> value;
};

struct BtsNavigationEventStream {
    std::shared_ptr<beyond_the_stars::NavigationEventStream> value;
};
struct BtsNavigationQueryObserver {
    std::shared_ptr<beyond_the_stars::NavigationQueryObserver> value;
};

struct BtsNavigationQueryPolicy {
    std::shared_ptr<const beyond_the_stars::NavigationQueryPolicy> value;
};

struct BtsNavigationProvider {
    std::shared_ptr<const beyond_the_stars::INavigationProvider> value;
};

struct BtsNavigationVolume {
    std::shared_ptr<beyond_the_stars::Volume> value;
};

struct BtsNavigationInspection {
    beyond_the_stars::NavigationInspection value;
};
struct BtsRetainedConstraint {
    std::shared_ptr<const beyond_the_stars::TrajectoryConstraint> value;
};
struct BtsNavigationPath {
    beyond_the_stars::Path value;
};

struct BtsNavigationModifiers {
    std::shared_ptr<beyond_the_stars::NavigationModifierSystem> value;
};

struct BtsNavigationWorld {
    std::shared_ptr<beyond_the_stars::VolumeRegistry> value{
        std::make_shared<beyond_the_stars::VolumeRegistry>()};
};

struct BtsNavigationSnapshot {
    std::shared_ptr<const beyond_the_stars::NavigationSnapshot> value;
};

struct BtsNavigationScheduler {
    std::shared_ptr<beyond_the_stars::NavigationQueryScheduler> value;
};

struct BtsNavigationQuery {
    beyond_the_stars::NavigationQueryHandle value;
};

struct BtsNavigationTrajectory {
    beyond_the_stars::NavigationTrajectory value;
};

struct BtsMotionPlan {
    beyond_the_stars::MotionPlan value;
};

struct BtsNavigationAction {
    beyond_the_stars::NavigationPendingAction value;
};

struct BtsMovementController {
    std::unique_ptr<beyond_the_stars::MovementController> value;
};

struct BtsGroundNavigation {
#if defined(BEYONDTHESTARS_HAS_GROUND)
    std::shared_ptr<beyond_the_stars::GroundNavigationProvider> value;
#endif
};

struct BtsGroundDebugSnapshot {
#if defined(BEYONDTHESTARS_HAS_GROUND)
    beyond_the_stars::GroundDebugSnapshot value;
#endif
};

struct BtsNavigationEngine {
    std::unique_ptr<beyond_the_stars::NavigationEngine> value;
};

struct BtsNavigationEngineRequest {
    beyond_the_stars::NavigationEngineRequest value;
};

namespace beyond_the_stars::ffi_detail {

[[nodiscard]] Vec3 convert(BtsVec3 value) noexcept;
[[nodiscard]] BtsVec3 convert(Vec3 value) noexcept;
/// Shared, prefix-safe decoder for both standalone controller and Engine observations.
[[nodiscard]] MovementState convertMovementState(const BtsMovementState& state) noexcept;
void copyMovementState(const MovementState& state, BtsMovementState& output) noexcept;
[[nodiscard]] BtsPathPoint convert(const PathPoint& point) noexcept;
void copyMovement(const MovementCommand& command, BtsMovementCommand& output);
void writeTrajectorySample(BtsNavigationTrajectorySample& output,
                           const NavigationTrajectorySample& sample) noexcept;
[[nodiscard]] std::optional<SearchAlgorithm>
convertAlgorithm(BtsNavigationSearchAlgorithm algorithm) noexcept;
[[nodiscard]] std::optional<QueryOptions>
convertQuery(const BtsNavigationPathQuery* query) noexcept;
inline void applyTraversalCosts(QueryOptions& options,
                                const BtsNavigationTraversalCosts& costs) noexcept {
    options.traversal.slopeWeight = costs.slope_weight;
    options.traversal.actionWeight = costs.action_weight;
}
[[nodiscard]] float maximumInterVolumeGap(const BtsNavigationPathQuery* query) noexcept;
[[nodiscard]] BtsNavigationStatus pathStatus(const PathResult& result) noexcept;
[[nodiscard]] BtsNavigationStatus createPath(PathResult result,
                                             BtsNavigationPath** outputPath) noexcept;
[[nodiscard]] std::optional<NavigationTrajectorySettings>
convertTrajectorySettings(const BtsNavigationTrajectorySettings* settings) noexcept;
[[nodiscard]] std::optional<SmoothingSettings>
convertSmoothingSettings(const BtsSmoothingSettings* policy) noexcept;
[[nodiscard]] std::optional<NavigationAgentProfile>
convertAgentProfile(const BtsNavigationAgentProfile* profile);
[[nodiscard]] std::optional<MovementControllerSettings>
convertMovementSettings(const BtsMovementControllerSettings* settings) noexcept;
[[nodiscard]] BtsNavigationQueryState convertQueryState(NavigationQueryState state) noexcept;
#if defined(BEYONDTHESTARS_HAS_GROUND)
[[nodiscard]] std::optional<GroundBuildSettings>
convertGroundSettings(const BtsGroundNavigationSettings* settings) noexcept;
void writeGroundInfo(BtsGroundNavigationInfo& output, const GroundField& field) noexcept;
#endif

} // namespace beyond_the_stars::ffi_detail
