#include <beyond_the_stars/ffi/native_api_internal.h>
#include <beyond_the_stars/navigation/foundation/navigation_action.h>
#include <beyond_the_stars/navigation/foundation/navigation_domain.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/pathfinding/core/navigation_pathing_types.h>
#include <beyond_the_stars/navigation/pathfinding/core/query_options.h>
#include <beyond_the_stars/navigation/runtime/agent_profile.h>
#include <beyond_the_stars/navigation/volume/volume_build_settings.h>

#include <algorithm>
#include <array>
#include <cstring>
#include <limits>
#include <vector>

namespace beyond_the_stars::ffi_detail {
namespace {

struct LastError {
    BtsNavigationStatus status{BTS_NAVIGATION_SUCCESS};
    std::array<char, 256> message{};
};

thread_local LastError lastError;

} // namespace

BtsNavigationStatus fail(BtsNavigationStatus status, std::string_view message) noexcept {
    lastError.status = status;
    lastError.message.fill('\0');
    const std::size_t count = std::min(message.size(), lastError.message.size() - 1);
    std::memcpy(lastError.message.data(), message.data(), count);
    return status;
}

BtsNavigationStatus protectFailure(BtsNavigationStatus status, std::string_view message) noexcept {
    return fail(status, message);
}

BtsNavigationStatus copyLastError(BtsErrorInfo* error) noexcept {
    if (!validStructure(error, errorInfoSize))
        return BTS_NAVIGATION_INVALID_ARGUMENT;
    error->status = lastError.status;
    std::memcpy(error->message, lastError.message.data(), lastError.message.size());
    return BTS_NAVIGATION_SUCCESS;
}

Vec3 convert(BtsVec3 value) noexcept {
    return {value.x, value.y, value.z};
}

BtsVec3 convert(Vec3 value) noexcept {
    return {value.x, value.y, value.z};
}

BtsPathPoint convert(const PathPoint& point) noexcept {
    return {convert(point.position),
            convert(point.direction),
            convert(point.facingDirection),
            point.clearance,
            point.recommendedSpeed};
}

std::optional<SearchAlgorithm> convertAlgorithm(BtsNavigationSearchAlgorithm algorithm) noexcept {
    switch (algorithm) {
        case BTS_NAVIGATION_SEARCH_A_STAR:
            return SearchAlgorithm::aStar;
        case BTS_NAVIGATION_SEARCH_THETA_STAR:
            return SearchAlgorithm::thetaStar;
        case BTS_NAVIGATION_SEARCH_LAZY_THETA_STAR:
            return SearchAlgorithm::lazyThetaStar;
        case BTS_NAVIGATION_SEARCH_KINEMATIC_A_STAR:
            return SearchAlgorithm::kinematicAStar;
        default:
            return std::nullopt;
    }
}

std::optional<Heuristic> convertHeuristic(BtsNavigationHeuristic heuristic) noexcept {
    switch (heuristic) {
        case BTS_NAVIGATION_HEURISTIC_EUCLIDEAN:
            return Heuristic::euclidean;
        case BTS_NAVIGATION_HEURISTIC_MANHATTAN:
            return Heuristic::manhattan;
        default:
            return std::nullopt;
    }
}

std::optional<QueryOptions> convertQuery(const BtsNavigationPathQuery* query) noexcept {
    if (!validStructure(query, legacyPathQuerySize) || query->maximum_expanded_nodes == 0
        || query->maximum_expanded_nodes
               > static_cast<std::uint64_t>(std::numeric_limits<std::size_t>::max()))
        return std::nullopt;
    const Vec3 start = convert(query->start);
    const Vec3 goal = convert(query->goal);
    const auto algorithm = convertAlgorithm(query->algorithm);
    if (!start.finite() || !goal.finite() || !std::isfinite(query->agent_radius)
        || query->agent_radius < 0.0F || !algorithm)
        return std::nullopt;

    QueryOptions options;
    options.traversal.agentRadius = query->agent_radius;
    options.search.algorithm = *algorithm;
    options.search.maximumExpandedNodes = static_cast<std::size_t>(query->maximum_expanded_nodes);
    if (hasField(query,
                 offsetof(BtsNavigationPathQuery, preferred_clearance),
                 sizeof(query->preferred_clearance)))
        options.traversal.preferredClearance = query->preferred_clearance;
    if (hasField(query,
                 offsetof(BtsNavigationPathQuery, clearance_weight),
                 sizeof(query->clearance_weight)))
        options.traversal.clearanceWeight = query->clearance_weight;
    if (hasField(
            query, offsetof(BtsNavigationPathQuery, allow_partial), sizeof(query->allow_partial)))
        options.search.allowPartial = query->allow_partial != 0;
    if (hasField(query,
                 offsetof(BtsNavigationPathQuery, smoothing_subdivisions),
                 sizeof(query->smoothing_subdivisions)))
        options.postProcessing.smoothingSubdivisions = query->smoothing_subdivisions;
    if (hasField(query,
                 offsetof(BtsNavigationPathQuery, initial_direction),
                 sizeof(query->initial_direction)))
        options.kinematic.initialDirection = convert(query->initial_direction);
    if (hasField(query,
                 offsetof(BtsNavigationPathQuery, minimum_turning_radius),
                 sizeof(query->minimum_turning_radius)))
        options.kinematic.minimumTurningRadius = query->minimum_turning_radius;
    if (hasField(query,
                 offsetof(BtsNavigationPathQuery, maximum_turn_radians_per_step),
                 sizeof(query->maximum_turn_radians_per_step)))
        options.kinematic.maximumTurnRadiansPerStep = query->maximum_turn_radians_per_step;
    if (hasField(query,
                 offsetof(BtsNavigationPathQuery, maximum_pitch_radians),
                 sizeof(query->maximum_pitch_radians)))
        options.kinematic.maximumPitchRadians = query->maximum_pitch_radians;
    if (hasField(
            query, offsetof(BtsNavigationPathQuery, allow_reverse), sizeof(query->allow_reverse)))
        options.kinematic.allowReverse = query->allow_reverse != 0;
    if (hasField(query, offsetof(BtsNavigationPathQuery, heuristic), sizeof(query->heuristic))) {
        const auto heuristic = convertHeuristic(query->heuristic);
        if (!heuristic)
            return std::nullopt;
        options.search.heuristic = *heuristic;
    }
    if (hasField(
            query, offsetof(BtsNavigationPathQuery, connectivity), sizeof(query->connectivity)))
        options.search.connectivity = query->connectivity;
    if (hasField(query,
                 offsetof(BtsNavigationPathQuery, heuristic_weight),
                 sizeof(query->heuristic_weight)))
        options.search.heuristicWeight = query->heuristic_weight;
    if (hasField(query,
                 offsetof(BtsNavigationPathQuery, fixed_traversal_cost),
                 sizeof(query->fixed_traversal_cost)))
        options.traversal.fixedTraversalCost = query->fixed_traversal_cost;
    if (hasField(
            query, offsetof(BtsNavigationPathQuery, shortcut_path), sizeof(query->shortcut_path)))
        options.postProcessing.shortcutPath = query->shortcut_path != 0;
    if (hasField(query,
                 offsetof(BtsNavigationPathQuery, post_process_cost_tolerance),
                 sizeof(query->post_process_cost_tolerance)))
        options.postProcessing.postProcessCostTolerance = query->post_process_cost_tolerance;
    if (hasField(query,
                 offsetof(BtsNavigationPathQuery, corridor_sample_spacing),
                 sizeof(query->corridor_sample_spacing)))
        options.postProcessing.corridorSampleSpacing = query->corridor_sample_spacing;
    if (hasField(query,
                 offsetof(BtsNavigationPathQuery, trajectory_maximum_speed),
                 sizeof(query->trajectory_maximum_speed)))
        options.trajectory.maximumSpeed = query->trajectory_maximum_speed;
    if (hasField(query,
                 offsetof(BtsNavigationPathQuery, trajectory_maximum_lateral_acceleration),
                 sizeof(query->trajectory_maximum_lateral_acceleration)))
        options.trajectory.maximumLateralAcceleration =
            query->trajectory_maximum_lateral_acceleration;
    if (hasField(query,
                 offsetof(BtsNavigationPathQuery, hierarchy_enabled),
                 sizeof(query->hierarchy_enabled)))
        options.hierarchy.enabled = query->hierarchy_enabled != 0;
    if (hasField(query,
                 offsetof(BtsNavigationPathQuery, hierarchy_minimum_distance_voxels),
                 sizeof(query->hierarchy_minimum_distance_voxels))) {
        if (query->hierarchy_minimum_distance_voxels
            > static_cast<std::uint64_t>(std::numeric_limits<std::size_t>::max()))
            return std::nullopt;
        options.hierarchy.minimumDistanceVoxels =
            static_cast<std::size_t>(query->hierarchy_minimum_distance_voxels);
    }
    if (hasField(query,
                 offsetof(BtsNavigationPathQuery, hierarchy_maximum_expanded_nodes),
                 sizeof(query->hierarchy_maximum_expanded_nodes))) {
        if (query->hierarchy_maximum_expanded_nodes
            > static_cast<std::uint64_t>(std::numeric_limits<std::size_t>::max()))
            return std::nullopt;
        options.hierarchy.maximumExpandedNodes =
            static_cast<std::size_t>(query->hierarchy_maximum_expanded_nodes);
    }
    if (hasField(query,
                 offsetof(BtsNavigationPathQuery, vertical_movement_cost_multiplier),
                 sizeof(query->vertical_movement_cost_multiplier)))
        options.kinematic.verticalMovementCostMultiplier = query->vertical_movement_cost_multiplier;
    if (hasField(query,
                 offsetof(BtsNavigationPathQuery, reverse_cost_multiplier),
                 sizeof(query->reverse_cost_multiplier)))
        options.kinematic.reverseCostMultiplier = query->reverse_cost_multiplier;
    if (hasField(query,
                 offsetof(BtsNavigationPathQuery, require_goal_direction),
                 sizeof(query->require_goal_direction)))
        options.kinematic.requireGoalDirection = query->require_goal_direction != 0;
    if (hasField(
            query, offsetof(BtsNavigationPathQuery, goal_direction), sizeof(query->goal_direction)))
        options.kinematic.goalDirection = convert(query->goal_direction);
    if (hasField(query,
                 offsetof(BtsNavigationPathQuery, goal_direction_tolerance_radians),
                 sizeof(query->goal_direction_tolerance_radians)))
        options.kinematic.goalDirectionToleranceRadians = query->goal_direction_tolerance_radians;
    return options.valid() ? std::optional<QueryOptions>{std::move(options)} : std::nullopt;
}

float maximumInterVolumeGap(const BtsNavigationPathQuery* query) noexcept {
    if (!hasField(query,
                  offsetof(BtsNavigationPathQuery, maximum_inter_volume_gap),
                  sizeof(query->maximum_inter_volume_gap)))
        return 0.0F;
    return std::isfinite(query->maximum_inter_volume_gap) && query->maximum_inter_volume_gap >= 0.0F
               ? query->maximum_inter_volume_gap
               : -1.0F;
}

BtsNavigationStatus pathStatus(const PathResult& result) noexcept {
    switch (result.status) {
        case PathStatus::success:
        case PathStatus::partial:
            return BTS_NAVIGATION_SUCCESS;
        case PathStatus::noPath:
        case PathStatus::staleVolume:
            return BTS_NAVIGATION_NO_PATH;
        case PathStatus::invalidRequest:
            return BTS_NAVIGATION_INVALID_ARGUMENT;
        case PathStatus::budgetExceeded:
            return BTS_NAVIGATION_BUDGET_EXCEEDED;
        case PathStatus::cancelled:
            return BTS_NAVIGATION_CANCELLED;
        case PathStatus::timedOut:
            return BTS_NAVIGATION_TIMED_OUT;
    }
    return BTS_NAVIGATION_INTERNAL_ERROR;
}

BtsNavigationStatus createPath(PathResult result, BtsNavigationPath** outputPath) noexcept {
    if (!outputPath)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "output path is null");
    *outputPath = nullptr;
    const BtsNavigationStatus status = pathStatus(result);
    if (status != BTS_NAVIGATION_SUCCESS)
        return fail(status, result.message.empty() ? "path query failed" : result.message);
    return protect([&]() -> BtsNavigationStatus {
        auto path = std::make_unique<BtsNavigationPath>();
        path->value = std::move(result.path);
        *outputPath = path.release();
        return BTS_NAVIGATION_SUCCESS;
    });
}

std::optional<NavigationTrajectorySettings>
convertTrajectorySettings(const BtsNavigationTrajectorySettings* settings) noexcept {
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
convertAgentProfile(const BtsNavigationAgentProfile* profile) {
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
convertMovementSettings(const BtsMovementControllerSettings* settings) noexcept {
    if (!validStructure(settings, movementSettingsSize))
        return std::nullopt;
    MovementControllerSettings converted;
    converted.waypointTolerance = settings->waypoint_tolerance;
    converted.lookAheadDistance = settings->look_ahead_distance;
    converted.slowdownDistance = settings->slowdown_distance;
    if (hasField(settings,
                 offsetof(BtsMovementControllerSettings, minimum_progress_distance),
                 sizeof(settings->minimum_progress_distance)))
        converted.progress.minimumProgressDistance = settings->minimum_progress_distance;
    if (hasField(settings,
                 offsetof(BtsMovementControllerSettings, stall_timeout_seconds),
                 sizeof(settings->stall_timeout_seconds)))
        converted.progress.stallTimeoutSeconds = settings->stall_timeout_seconds;
    if (hasField(settings,
                 offsetof(BtsMovementControllerSettings, maximum_progress_sample_seconds),
                 sizeof(settings->maximum_progress_sample_seconds)))
        converted.progress.maximumSampleSeconds = settings->maximum_progress_sample_seconds;
    return converted.valid() ? std::optional{converted} : std::nullopt;
}

BtsNavigationQueryState convertQueryState(NavigationQueryState state) noexcept {
    switch (state) {
        case NavigationQueryState::rejected:
            return BTS_NAVIGATION_QUERY_REJECTED;
        case NavigationQueryState::queued:
            return BTS_NAVIGATION_QUERY_QUEUED;
        case NavigationQueryState::running:
            return BTS_NAVIGATION_QUERY_RUNNING;
        case NavigationQueryState::succeeded:
            return BTS_NAVIGATION_QUERY_SUCCEEDED;
        case NavigationQueryState::failed:
            return BTS_NAVIGATION_QUERY_FAILED;
        case NavigationQueryState::cancelled:
            return BTS_NAVIGATION_QUERY_CANCELLED;
        case NavigationQueryState::timedOut:
            return BTS_NAVIGATION_QUERY_TIMED_OUT;
    }
    return BTS_NAVIGATION_QUERY_REJECTED;
}

} // namespace beyond_the_stars::ffi_detail

extern "C" {

uint32_t BTS_NATIVE_CALL bts_native_api_version(void) {
    return BTS_NATIVE_ABI_VERSION_MAJOR;
}

BtsNavigationStatus BTS_NATIVE_CALL bts_native_get_version(BtsNativeVersionInfo* versionInfo) {
    using namespace beyond_the_stars::ffi_detail;
    if (!validStructure(versionInfo, legacyVersionInfoSize))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid version info structure");
    versionInfo->api_major = BTS_NATIVE_ABI_VERSION_MAJOR;
    versionInfo->api_minor = BTS_NATIVE_ABI_VERSION_MINOR;
    versionInfo->api_patch = BTS_NATIVE_ABI_VERSION_PATCH;
    versionInfo->capabilities =
        BTS_NATIVE_CAPABILITY_VOLUME_QUERY | BTS_NATIVE_CAPABILITY_CLEARANCE
        | BTS_NATIVE_CAPABILITY_KINEMATIC_QUERY | BTS_NATIVE_CAPABILITY_SNAPSHOTS
        | BTS_NATIVE_CAPABILITY_ASYNC_QUERIES | BTS_NATIVE_CAPABILITY_TRAJECTORIES
        | BTS_NATIVE_CAPABILITY_MOVEMENT | BTS_NATIVE_CAPABILITY_DIAGNOSTICS
        | BTS_NATIVE_CAPABILITY_VERSIONED_DISPATCH | BTS_NATIVE_CAPABILITY_ENGINE;
#if defined(BEYONDTHESTARS_HAS_GROUND)
    versionInfo->capabilities |= BTS_NATIVE_CAPABILITY_GROUND_NAVIGATION
                                 | BTS_NATIVE_CAPABILITY_GROUND_DEBUG
                                 | BTS_NATIVE_CAPABILITY_GROUND_STREAMING;
#endif
    if (hasField(versionInfo,
                 offsetof(BtsNativeVersionInfo, product_major),
                 sizeof(versionInfo->product_major)))
        versionInfo->product_major = BTS_PRODUCT_VERSION_MAJOR;
    if (hasField(versionInfo,
                 offsetof(BtsNativeVersionInfo, product_minor),
                 sizeof(versionInfo->product_minor)))
        versionInfo->product_minor = BTS_PRODUCT_VERSION_MINOR;
    if (hasField(versionInfo,
                 offsetof(BtsNativeVersionInfo, product_patch),
                 sizeof(versionInfo->product_patch)))
        versionInfo->product_patch = BTS_PRODUCT_VERSION_PATCH;
    return BTS_NAVIGATION_SUCCESS;
}

BtsNavigationStatus BTS_NATIVE_CALL bts_native_get_last_error(BtsErrorInfo* error) {
    return beyond_the_stars::ffi_detail::copyLastError(error);
}

BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_volume_create(
    const BtsNavigationVolumeCreateInfo* createInfo, BtsNavigationVolume** outputVolume) {
    using namespace beyond_the_stars;
    using namespace beyond_the_stars::ffi_detail;
    if (!outputVolume)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "output volume is null");
    *outputVolume = nullptr;
    if (!validStructure(createInfo, volumeCreateInfoSize))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid volume create structure");
    const Aabb bounds{convert(createInfo->bounds.min), convert(createInfo->bounds.max)};
    if (!bounds.valid() || !std::isfinite(createInfo->voxel_size) || createInfo->voxel_size <= 0.0F
        || createInfo->maximum_voxels == 0
        || (createInfo->maximum_distance_field_voxels != 0
            && (!std::isfinite(createInfo->maximum_propagated_distance)
                || createInfo->maximum_propagated_distance <= 0.0F)))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid volume settings");
    return protect([&]() -> BtsNavigationStatus {
        VolumeBuildSettings settings;
        settings.voxelSize = createInfo->voxel_size;
        settings.maximumVoxelCount = createInfo->maximum_voxels;
        settings.maximumPropagatedDistanceFieldVoxelCount =
            createInfo->maximum_distance_field_voxels;
        settings.maximumPropagatedDistance = createInfo->maximum_propagated_distance;
        auto built = Volume::empty(bounds, settings);
        if (!built)
            return fail(BTS_NAVIGATION_BUILD_FAILED, "volume build failed");
        auto volume = std::make_unique<BtsNavigationVolume>();
        volume->value = std::move(built.volume);
        *outputVolume = volume.release();
        return BTS_NAVIGATION_SUCCESS;
    });
}

BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_volume_create_empty(
    BtsAabb bounds, float voxelSize, uint64_t maximumVoxels, BtsNavigationVolume** outputVolume) {
    BtsNavigationVolumeCreateInfo createInfo = BTS_NAVIGATION_VOLUME_CREATE_INFO_INIT;
    createInfo.bounds = bounds;
    createInfo.voxel_size = voxelSize;
    createInfo.maximum_voxels = maximumVoxels;
    return bts_navigation_volume_create(&createInfo, outputVolume);
}

void BTS_NATIVE_CALL bts_navigation_volume_destroy(BtsNavigationVolume* volume) {
    delete volume;
}

uint64_t BTS_NATIVE_CALL bts_navigation_volume_id(const BtsNavigationVolume* volume) {
    return volume && volume->value ? volume->value->id() : 0;
}

BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_volume_set_occupied(
    BtsNavigationVolume* volume, int32_t x, int32_t y, int32_t z, int occupied) {
    using namespace beyond_the_stars;
    using namespace beyond_the_stars::ffi_detail;
    if (!volume || !volume->value)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid volume handle");
    return protect([&]() -> BtsNavigationStatus {
        const Int3 coordinate{x, y, z};
        if (!volume->value->contains(coordinate))
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "voxel is outside the volume");
        static_cast<void>(volume->value->setOccupied(coordinate, occupied != 0));
        return BTS_NAVIGATION_SUCCESS;
    });
}

BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_volume_replace_occupied(BtsNavigationVolume* volume,
                                       const BtsAabb* area,
                                       const BtsInt3* occupiedCoordinates,
                                       uint64_t occupiedCount,
                                       uint64_t* outputChangedCount) {
    using namespace beyond_the_stars;
    using namespace beyond_the_stars::ffi_detail;
    if (outputChangedCount)
        *outputChangedCount = 0;
    if (!volume || !volume->value || !area || !outputChangedCount
        || (occupiedCount != 0 && !occupiedCoordinates)
        || occupiedCount > std::numeric_limits<std::size_t>::max())
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid occupancy replacement");

    const Aabb replacementArea{convert(area->min), convert(area->max)};
    if (!replacementArea.valid())
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid occupancy replacement area");

    return protect([&]() -> BtsNavigationStatus {
        std::vector<Int3> coordinates;
        coordinates.reserve(static_cast<std::size_t>(occupiedCount));
        for (uint64_t index = 0; index < occupiedCount; ++index) {
            const BtsInt3 source = occupiedCoordinates[index];
            const Int3 coordinate{source.x, source.y, source.z};
            if (!volume->value->contains(coordinate)
                || !replacementArea.intersects(volume->value->voxelBounds(coordinate)))
                return fail(BTS_NAVIGATION_INVALID_ARGUMENT,
                            "replacement coordinate is outside its volume area");
            coordinates.push_back(coordinate);
        }
        std::sort(coordinates.begin(), coordinates.end(), [](Int3 lhs, Int3 rhs) {
            if (lhs.z != rhs.z)
                return lhs.z < rhs.z;
            if (lhs.y != rhs.y)
                return lhs.y < rhs.y;
            return lhs.x < rhs.x;
        });
        if (std::adjacent_find(coordinates.begin(), coordinates.end()) != coordinates.end())
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "replacement coordinates must be unique");
        *outputChangedCount = volume->value->replaceOccupied(replacementArea, coordinates);
        return BTS_NAVIGATION_SUCCESS;
    });
}

BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_find_path(const BtsNavigationVolume* volume,
                                                             BtsVec3 start,
                                                             BtsVec3 goal,
                                                             float agentRadius,
                                                             BtsNavigationPath** outputPath) {
    BtsNavigationPathQuery query = BTS_NAVIGATION_PATH_QUERY_INIT;
    query.start = start;
    query.goal = goal;
    query.agent_radius = agentRadius;
    return bts_navigation_path_find(volume, &query, outputPath);
}

BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_path_find(const BtsNavigationVolume* volume,
                                                             const BtsNavigationPathQuery* query,
                                                             BtsNavigationPath** outputPath) {
    using namespace beyond_the_stars;
    using namespace beyond_the_stars::ffi_detail;
    if (outputPath)
        *outputPath = nullptr;
    const auto options = convertQuery(query);
    if (!volume || !volume->value || !outputPath || !options)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid path query");
    return protect([&]() -> BtsNavigationStatus {
        return createPath(
            NavigationPlanner::findPath(
                *volume->value, convert(query->start), convert(query->goal), *options),
            outputPath);
    });
}

void BTS_NATIVE_CALL bts_navigation_path_destroy(BtsNavigationPath* path) {
    delete path;
}

size_t BTS_NATIVE_CALL bts_navigation_path_point_count(const BtsNavigationPath* path) {
    return path ? path->value.points.size() : 0;
}

BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_path_get_count(const BtsNavigationPath* path,
                                                                  uint64_t* outputCount) {
    using namespace beyond_the_stars::ffi_detail;
    if (!path || !outputCount)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid path count request");
    *outputCount = static_cast<uint64_t>(path->value.points.size());
    return BTS_NAVIGATION_SUCCESS;
}

BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_path_point(const BtsNavigationPath* path,
                                                              size_t index,
                                                              BtsPathPoint* outputPoint) {
    using namespace beyond_the_stars::ffi_detail;
    if (!outputPoint)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "output point is null");
    BtsNavigationPathPointInfo pointInfo = BTS_NAVIGATION_PATH_POINT_INFO_INIT;
    const BtsNavigationStatus status = bts_navigation_path_get_point(path, index, &pointInfo);
    if (status == BTS_NAVIGATION_SUCCESS)
        *outputPoint = pointInfo.point;
    return status;
}

BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_path_get_point(
    const BtsNavigationPath* path, uint64_t index, BtsNavigationPathPointInfo* outputPoint) {
    using namespace beyond_the_stars::ffi_detail;
    if (!path || !validStructure(outputPoint, pathPointInfoSize)
        || index > static_cast<uint64_t>(std::numeric_limits<std::size_t>::max()))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid path point request");
    const auto nativeIndex = static_cast<std::size_t>(index);
    if (nativeIndex >= path->value.points.size())
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid path point request");
    outputPoint->point = convert(path->value.points[nativeIndex]);
    return BTS_NAVIGATION_SUCCESS;
}

BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_path_get_info(const BtsNavigationPath* path, BtsNavigationPathInfo* outputInfo) {
    using namespace beyond_the_stars::ffi_detail;
    if (!path || !validStructure(outputInfo, pathInfoSize))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid path info request");
    outputInfo->point_count = static_cast<uint64_t>(path->value.points.size());
    outputInfo->cost = path->value.cost;
    outputInfo->length = path->value.length;
    outputInfo->minimum_clearance = path->value.minimumClearance;
    outputInfo->expanded_nodes = path->value.expandedNodes;
    outputInfo->line_of_sight_checks = path->value.lineOfSightChecks;
    return BTS_NAVIGATION_SUCCESS;
}

} // extern "C"
