#include <beyond_the_stars/navigation/foundation/navigation_shape.h>
#include <beyond_the_stars/navigation/foundation/navigation_transform.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/pathfinding/core/navigation_pathing_types.h>
#include <beyond_the_stars/navigation/pathfinding/core/navigation_planner.h>
#include <beyond_the_stars/navigation/pathfinding/core/query_options.h>
#include <beyond_the_stars/navigation/pathfinding/dynamic/navigation_dynamic_replanner.h>
#include <beyond_the_stars/navigation/runtime/agent_profile.h>
#include <beyond_the_stars/navigation/runtime/movement_controller.h>
#include <beyond_the_stars/navigation/runtime/navigation_dynamic_occlusion.h>
#include <beyond_the_stars/navigation/trajectory/navigation_trajectory.h>
#include <beyond_the_stars/navigation/volume/volume_build_settings.h>
#include <beyond_the_stars/navigation/volume/volume_builder.h>
#include <beyond_the_stars/test_lab/lab_runner.h>
#include <beyond_the_stars/test_lab/obstacle_motion.h>
#include <beyond_the_stars/test_lab/physics_world.h>
#include <beyond_the_stars/test_lab/scenario.h>
#include <beyond_the_stars/test_lab/telemetry.h>
#include <beyond_the_stars/test_lab/terrain.h>

#include <algorithm>
#include <array>
#include <cctype>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>
#include <memory>
#include <queue>
#include <ratio>
#include <string>
#include <system_error>
#include <unordered_set>
#include <utility>

#include <nlohmann/json.hpp>
#include <nlohmann/json_fwd.hpp>

namespace beyond_the_stars::test_lab {
namespace {

struct RunMetrics {
    bool passed{};
    bool reachedGoal{};
    bool deterministic{};
    bool oracleAgreement{};
    bool initialPathFound{};
    bool physicsFinite{true};
    bool navigationVolumeContainment{true};
    std::string failure;
    std::size_t steps{};
    std::size_t replans{};
    std::size_t successfulReplans{};
    std::size_t validPathCycles{};
    std::size_t partialRepairs{};
    std::size_t fullReplans{};
    std::size_t failedReplans{};
    std::size_t obstacleContacts{};
    std::size_t initialExpandedNodes{};
    float initialPathLength{};
    float initialMinimumClearance{};
    float minimumObservedClearance{std::numeric_limits<float>::infinity()};
    float minimumObstacleSeparation{std::numeric_limits<float>::infinity()};
    float maximumObservedSpeed{};
    float finalGoalDistance{std::numeric_limits<float>::infinity()};
    double initialQueryMilliseconds{};
    double simulationSeconds{};
    double wallClockMilliseconds{};
};

[[nodiscard]] nlohmann::json summaryJson(const Scenario& scenario, const RunMetrics& metrics) {
    return {
        {"schema_version", 2},
        {"scenario", scenario.name},
        {"passed", metrics.passed},
        {"failure", metrics.failure},
        {"checks",
         {{"initial_path_found", metrics.initialPathFound},
          {"deterministic_replay", metrics.deterministic},
          {"cardinal_reachability_oracle", metrics.oracleAgreement},
          {"physics_finite", metrics.physicsFinite},
          {"navigation_volume_containment", metrics.navigationVolumeContainment},
          {"goal_reached", metrics.reachedGoal},
          {"collision_free", metrics.obstacleContacts == 0U},
          {"obstacle_separation_meets_expectation",
           metrics.minimumObstacleSeparation >= scenario.expectations.minimumObstacleSeparation},
          {"successful_replans_meet_expectation",
           metrics.successfulReplans >= scenario.expectations.minimumSuccessfulReplans},
          {"dynamic_repairs_meet_expectation",
           metrics.partialRepairs + metrics.fullReplans
               >= scenario.expectations.minimumPathRepairs},
          {"failed_replans_within_limit",
           metrics.failedReplans <= scenario.expectations.maximumFailedReplans},
          {"clearance_meets_expectation",
           metrics.minimumObservedClearance >= scenario.expectations.minimumObservedClearance},
          {"initial_query_within_budget",
           metrics.initialQueryMilliseconds
               <= static_cast<double>(scenario.maximumInitialQueryMilliseconds)}}},
        {"metrics",
         {{"steps", metrics.steps},
          {"simulation_seconds", metrics.simulationSeconds},
          {"wall_clock_milliseconds", metrics.wallClockMilliseconds},
          {"replans", metrics.replans},
          {"successful_replans", metrics.successfulReplans},
          {"valid_path_cycles", metrics.validPathCycles},
          {"partial_repairs", metrics.partialRepairs},
          {"full_replans", metrics.fullReplans},
          {"failed_replans", metrics.failedReplans},
          {"obstacle_contacts", metrics.obstacleContacts},
          {"initial_query_milliseconds", metrics.initialQueryMilliseconds},
          {"initial_expanded_nodes", metrics.initialExpandedNodes},
          {"initial_path_length", metrics.initialPathLength},
          {"initial_minimum_clearance", metrics.initialMinimumClearance},
          {"minimum_observed_clearance", metrics.minimumObservedClearance},
          {"minimum_obstacle_separation", metrics.minimumObstacleSeparation},
          {"maximum_observed_speed", metrics.maximumObservedSpeed},
          {"final_goal_distance", metrics.finalGoalDistance}}},
        {"expectations",
         {{"minimum_successful_replans", scenario.expectations.minimumSuccessfulReplans},
          {"minimum_path_repairs", scenario.expectations.minimumPathRepairs},
          {"maximum_failed_replans", scenario.expectations.maximumFailedReplans},
          {"maximum_obstacle_contacts", scenario.expectations.maximumObstacleContacts},
          {"minimum_observed_clearance", scenario.expectations.minimumObservedClearance},
          {"minimum_obstacle_separation", scenario.expectations.minimumObstacleSeparation}}}};
}

[[nodiscard]] bool
writeJson(const std::filesystem::path& path, const nlohmann::json& value, std::string& error) {
    std::ofstream output(path);
    if (!output) {
        error = "cannot create " + path.string();
        return false;
    }
    output << value.dump(2) << '\n';
    if (!output) {
        error = "cannot write " + path.string();
        return false;
    }
    return true;
}

[[nodiscard]] bool pathsEquivalent(const Path& first, const Path& second) {
    if (first.points.size() != second.points.size()
        || std::abs(first.length - second.length) > 1.0e-4F) {
        return false;
    }
    for (std::size_t index = 0; index < first.points.size(); ++index) {
        if (distance(first.points[index].position, second.points[index].position) > 1.0e-4F) {
            return false;
        }
    }
    return true;
}

[[nodiscard]] QueryOptions queryOptions(const Scenario& scenario) {
    QueryOptions options;
    options.search.algorithm = SearchAlgorithm::lazyThetaStar;
    options.search.maximumExpandedNodes = 500'000;
    options.search.connectivity = 26;
    options.traversal.agentRadius = scenario.agent.radius;
    options.traversal.preferredClearance =
        scenario.agent.radius + scenario.agent.preferredClearanceMargin;
    options.traversal.clearanceWeight = 0.35F;
    options.postProcessing.shortcutPath = true;
    options.postProcessing.smoothingSubdivisions = 1;
    options.postProcessing.corridorSampleSpacing = 0.5F;
    options.trajectory.maximumSpeed = scenario.agent.maximumSpeed;
    options.trajectory.maximumLateralAcceleration = scenario.agent.maximumAcceleration;
    options.hierarchy.enabled = true;
    options.hierarchy.minimumDistanceVoxels = 24;
    return options;
}

[[nodiscard]] bool
installPath(MovementController& controller, Path path, const Volume& volume, float agentRadius) {
    NavigationTrajectorySettings settings;
    settings.agentRadius = agentRadius;
    settings.maximumChordLength = 0.35F;
    settings.maximumCurveDeviation = 0.05F;
    auto trajectory = NavigationTrajectory::build(path, volume, settings);
    if (trajectory && trajectory.trajectory.has_value()) {
        return controller.setTrajectory(std::move(*trajectory.trajectory));
    }
    return controller.setPath(std::move(path));
}

void recordFailure(RunMetrics& metrics, std::string failure) {
    if (metrics.failure.empty()) {
        metrics.failure = std::move(failure);
    }
}

[[nodiscard]] std::string recordingTitle(std::string value) {
    bool capitalize = true;
    for (char& character : value) {
        if (character == '-' || character == '_') {
            character = ' ';
            capitalize = true;
        } else if (capitalize) {
            character = static_cast<char>(std::toupper(static_cast<unsigned char>(character)));
            capitalize = false;
        }
    }
    return value;
}

[[nodiscard]] float obstacleSeparation(Vec3 agentPosition,
                                       float agentRadius,
                                       Vec3 obstaclePosition,
                                       Vec3 obstacleHalfExtents) noexcept {
    const Vec3 delta{
        std::max(std::abs(agentPosition.x - obstaclePosition.x) - obstacleHalfExtents.x, 0.0F),
        std::max(std::abs(agentPosition.y - obstaclePosition.y) - obstacleHalfExtents.y, 0.0F),
        std::max(std::abs(agentPosition.z - obstaclePosition.z) - obstacleHalfExtents.z, 0.0F)};
    return delta.length() - agentRadius;
}

[[nodiscard]] bool cardinallyReachable(const Volume& volume,
                                       Int3 start,
                                       Int3 goal,
                                       float agentRadius,
                                       std::size_t maximumVisitedVoxels) {
    if (start == goal)
        return true;
    constexpr std::array<Int3, 6> directions{
        {{1, 0, 0}, {-1, 0, 0}, {0, 1, 0}, {0, -1, 0}, {0, 0, 1}, {0, 0, -1}}};
    std::queue<Int3> pending;
    std::unordered_set<Int3, Int3Hash> visited;
    visited.reserve(std::min<std::size_t>(maximumVisitedVoxels, 262'144U));
    visited.insert(start);
    pending.push(start);
    while (!pending.empty() && visited.size() < maximumVisitedVoxels) {
        const Int3 current = pending.front();
        pending.pop();
        for (const Int3 direction : directions) {
            const Int3 next = current + direction;
            if (visited.contains(next) || !volume.traversable(next, agentRadius)) {
                continue;
            }
            if (next == goal)
                return true;
            visited.insert(next);
            pending.push(next);
        }
    }
    return false;
}

} // namespace

int runLab(const LabRunOptions& options) {
    const auto wallClockStart = std::chrono::steady_clock::now();
    const auto loaded = loadScenario(options.scenarioPath);
    if (!loaded) {
        std::cerr << "scenario_error: " << loaded.error << '\n';
        return 2;
    }
    const auto& scenario = loaded.scenario;
    RunMetrics metrics;

    std::error_code filesystemError;
    std::filesystem::create_directories(options.outputDirectory, filesystemError);
    if (filesystemError) {
        std::cerr << "output_error: " << filesystemError.message() << '\n';
        return 2;
    }
    std::filesystem::copy_file(options.scenarioPath,
                               options.outputDirectory / "scenario.json",
                               std::filesystem::copy_options::overwrite_existing,
                               filesystemError);
    if (filesystemError) {
        std::cerr << "output_error: cannot copy scenario: " << filesystemError.message() << '\n';
        return 2;
    }

    const Terrain terrain(scenario);
    if (!terrain.valid()) {
        std::cerr << "terrain_error: generated terrain is invalid\n";
        return 2;
    }

    VolumeBuildSettings buildSettings;
    buildSettings.voxelSize = scenario.navigationVoxelSize;
    buildSettings.obstaclePadding = 0.05F;
    buildSettings.maximumVoxelCount = 8'000'000;
    buildSettings.maximumPropagatedDistanceFieldVoxelCount = 8'000'000;
    buildSettings.maximumPropagatedDistance = 12.0F;
    const auto halfExtent = terrain.extent() * 0.5F;
    const Aabb bounds{{-halfExtent, -halfExtent, terrain.minimumHeight() - 2.0F},
                      {halfExtent, halfExtent, terrain.maximumHeight() + 8.0F}};
    auto built = VolumeBuilder{}.build(bounds, terrain.geometry(), buildSettings);
    if (!built) {
        std::cerr << "volume_error: " << built.message << '\n';
        return 2;
    }

    auto start = scenario.agent.start;
    auto goal = scenario.agent.goal;
    if (scenario.agent.snapToTerrain) {
        start.z = terrain.height(start.x, start.y) + scenario.agent.halfHeight
                  + scenario.agent.radius + 0.15F;
        goal.z = terrain.height(goal.x, goal.y) + scenario.agent.halfHeight + scenario.agent.radius
                 + 0.15F;
    }
    const auto startVoxel = built.volume->closestFree(start, scenario.agent.radius);
    const auto goalVoxel = built.volume->closestFree(goal, scenario.agent.radius);
    if (!startVoxel.has_value() || !goalVoxel.has_value()) {
        std::cerr << "volume_error: start or goal has no traversable voxel\n";
        return 2;
    }
    start = built.volume->voxelCenter(*startVoxel);
    goal = built.volume->voxelCenter(*goalVoxel);

    NavigationDynamicOcclusion dynamicObstacle(built.volume);
    NavigationDynamicOcclusion motionEnvelope(built.volume);
    auto obstacleSweep =
        sampleObstacleSweep(terrain, scenario.obstacle, 0.0F, scenario.obstacle.predictionSeconds);
    NavigationTransform obstacleTransform;
    obstacleTransform.translation = obstacleSweep.center;
    if (!dynamicObstacle.updateShape(NavigationShape::orientedBox(obstacleSweep.halfExtents),
                                     obstacleTransform)) {
        std::cerr << "volume_error: cannot install moving obstacle\n";
        return 2;
    }
    const auto initialObstacleVoxel =
        built.volume->worldToVoxel(sampleObstaclePosition(terrain, scenario.obstacle, 0.0F));
    if (dynamicObstacle.voxels().empty() || !initialObstacleVoxel
        || !built.volume->occupied(*initialObstacleVoxel)) {
        std::cerr << "volume_error: moving obstacle produced no occupancy\n";
        return 2;
    }
    const auto travelAxis = scenario.obstacle.travelAxis.normalized();
    auto envelopeExtents = scenario.obstacle.halfExtents
                           + Vec3{std::abs(travelAxis.x) * scenario.obstacle.travelDistance,
                                  std::abs(travelAxis.y) * scenario.obstacle.travelDistance,
                                  0.5F * (terrain.maximumHeight() - terrain.minimumHeight())};
    NavigationTransform envelopeTransform;
    envelopeTransform.translation = scenario.obstacle.center;
    envelopeTransform.translation.z = 0.5F * (terrain.minimumHeight() + terrain.maximumHeight())
                                      + scenario.obstacle.halfExtents.z;
    if (scenario.obstacle.reserveMotionEnvelope
        && !motionEnvelope.updateShape(NavigationShape::orientedBox(envelopeExtents),
                                       envelopeTransform)) {
        std::cerr << "volume_error: cannot install obstacle motion envelope\n";
        return 2;
    }

    const auto query = queryOptions(scenario);
    const auto initialQueryStart = std::chrono::steady_clock::now();
    auto initial = NavigationPlanner::findPath(*built.volume, start, goal, query);
    metrics.initialQueryMilliseconds = std::chrono::duration<double, std::milli>(
                                           std::chrono::steady_clock::now() - initialQueryStart)
                                           .count();
    metrics.initialPathFound = static_cast<bool>(initial);
    if (!initial) {
        std::cerr << "path_error: " << initial.message << '\n';
        return 2;
    }
    metrics.initialPathLength = initial.path.length;
    metrics.initialMinimumClearance = initial.path.minimumClearance;
    metrics.initialExpandedNodes = initial.path.expandedNodes;

    auto deterministicReplay = NavigationPlanner::findPath(*built.volume, start, goal, query);
    metrics.deterministic =
        deterministicReplay && pathsEquivalent(initial.path, deterministicReplay.path);
    metrics.oracleAgreement = cardinallyReachable(
        *built.volume, *startVoxel, *goalVoxel, scenario.agent.radius, 1'000'000U);

    NavigationAgentProfile profile;
    profile.radius = scenario.agent.radius;
    profile.height = 2.0F * (scenario.agent.halfHeight + scenario.agent.radius);
    profile.maximumSpeed = scenario.agent.maximumSpeed;
    profile.maximumAcceleration = scenario.agent.maximumAcceleration;
    profile.maximumDeceleration = scenario.agent.maximumAcceleration;
    profile.maximumJerk = scenario.agent.maximumAcceleration * 8.0F;
    MovementControllerSettings controllerSettings;
    controllerSettings.waypointTolerance = 0.4F;
    controllerSettings.lookAheadDistance = 1.5F;
    controllerSettings.slowdownDistance = 3.0F;
    MovementController controller(profile, controllerSettings);
    if (!installPath(controller, std::move(initial.path), *built.volume, scenario.agent.radius)) {
        std::cerr << "controller_error: cannot install initial path\n";
        return 2;
    }

    PhysicsWorld physics;
    if (!physics.initialize(terrain, scenario, start)) {
        std::cerr << "physics_error: " << physics.error() << '\n';
        return 2;
    }
    Telemetry telemetry;
    if (!telemetry.start(options.outputDirectory,
                         options.live,
                         options.spawnViewer,
                         recordingTitle(scenario.name))) {
        std::cerr << "telemetry_error: " << telemetry.error() << '\n';
        return 2;
    }
    const auto initialPhysics = physics.state();
    TelemetryFrame initialFrame;
    initialFrame.physics = initialPhysics;
    initialFrame.agentHalfExtents = {scenario.agent.radius,
                                     scenario.agent.radius,
                                     scenario.agent.halfHeight + scenario.agent.radius};
    initialFrame.obstacleHalfExtents = scenario.obstacle.halfExtents;
    initialFrame.goalDistance = distance(initialPhysics.position, goal);
    initialFrame.clearance =
        built.volume->clearanceAt(initialPhysics.position, buildSettings.maximumPropagatedDistance);
    initialFrame.obstacleSeparation = obstacleSeparation(initialPhysics.position,
                                                         scenario.agent.radius,
                                                         initialPhysics.obstaclePosition,
                                                         scenario.obstacle.halfExtents);
    metrics.minimumObstacleSeparation = initialFrame.obstacleSeparation;
    const auto logNavigation = [&](double simulationTime) {
        if (controller.path().points.size() < 2U)
            return true;
        if (!telemetry.logPath(controller.path(), simulationTime))
            return false;
        const auto* trajectory = controller.trajectory();
        return !trajectory || telemetry.logTrajectory(*trajectory, simulationTime);
    };
    if (!telemetry.logTerrain(terrain)
        || (scenario.obstacle.reserveMotionEnvelope
            && !telemetry.logMotionEnvelope(envelopeTransform.translation, envelopeExtents))
        || !logNavigation(0.0) || !telemetry.logFrame(initialFrame)
        || !telemetry.logEvent("run_started", scenario.name, 0.0) || !telemetry.flush()) {
        std::cerr << "telemetry_error: " << telemetry.error() << '\n';
        return 2;
    }
    auto previousVelocity = Vec3{};
    float replanClock{};
    NavigationDynamicReplanner replanner;
    for (std::size_t step = 0; step < scenario.maximumSteps; ++step) {
        const auto simulationTime = static_cast<float>(step) * scenario.timeStep;
        const auto current = physics.state();
        MovementState movement;
        movement.position = current.position;
        movement.velocity = current.velocity;
        movement.acceleration = (current.velocity - previousVelocity) / scenario.timeStep;
        if (current.velocity.lengthSquared() > 1.0e-4F) {
            movement.forward = current.velocity.normalized();
        }
        const auto command = controller.update(movement, scenario.timeStep);
        if (!command.valid) {
            recordFailure(metrics, "movement controller produced no valid command");
            break;
        }
        if (!physics.step(command.desiredVelocity, simulationTime, scenario.timeStep)) {
            metrics.physicsFinite = false;
            recordFailure(metrics, "physics step failed: " + physics.error());
            break;
        }

        const auto updated = physics.state();
        if (!built.volume->contains(updated.position)) {
            metrics.navigationVolumeContainment = false;
            recordFailure(metrics, "agent left the navigation volume");
            break;
        }
        previousVelocity = updated.velocity;
        metrics.steps = step + 1U;
        metrics.simulationSeconds =
            static_cast<double>(step + 1U) * static_cast<double>(scenario.timeStep);
        metrics.obstacleContacts = updated.obstacleContacts;
        metrics.maximumObservedSpeed =
            std::max(metrics.maximumObservedSpeed, updated.velocity.length());
        metrics.finalGoalDistance = distance(updated.position, goal);
        obstacleSweep = sampleObstacleSweep(terrain,
                                            scenario.obstacle,
                                            static_cast<float>(metrics.simulationSeconds),
                                            scenario.obstacle.predictionSeconds);
        obstacleTransform.translation = obstacleSweep.center;
        if (!dynamicObstacle.updateShape(NavigationShape::orientedBox(obstacleSweep.halfExtents),
                                         obstacleTransform)) {
            recordFailure(metrics, "dynamic navigation update failed");
            break;
        }
        const auto obstacleVoxel = built.volume->worldToVoxel(updated.obstaclePosition);
        if (dynamicObstacle.voxels().empty() || !obstacleVoxel
            || !built.volume->occupied(*obstacleVoxel)) {
            recordFailure(metrics, "dynamic obstacle occupancy diverged from physics");
            break;
        }
        const auto clearance =
            built.volume->clearanceAt(updated.position, buildSettings.maximumPropagatedDistance);
        metrics.minimumObservedClearance = std::min(metrics.minimumObservedClearance, clearance);
        const float currentObstacleSeparation = obstacleSeparation(updated.position,
                                                                   scenario.agent.radius,
                                                                   updated.obstaclePosition,
                                                                   scenario.obstacle.halfExtents);
        metrics.minimumObstacleSeparation =
            std::min(metrics.minimumObstacleSeparation, currentObstacleSeparation);

        replanClock += scenario.timeStep;
        if (replanClock >= scenario.replanIntervalSeconds) {
            replanClock = 0.0F;
            ++metrics.replans;
            auto replanned =
                replanner.repair(*built.volume, controller.path(), updated.position, goal, query);
            if (replanned.level == NavigationReplanLevel::localAvoidance) {
                if (installPath(controller,
                                std::move(replanned.query.path),
                                *built.volume,
                                scenario.agent.radius)) {
                    ++metrics.validPathCycles;
                    ++metrics.successfulReplans;
                    if (!logNavigation(metrics.simulationSeconds)) {
                        recordFailure(metrics, telemetry.error());
                        break;
                    }
                } else {
                    ++metrics.failedReplans;
                }
            } else if (replanned
                       && installPath(controller,
                                      std::move(replanned.query.path),
                                      *built.volume,
                                      scenario.agent.radius)) {
                if (replanned.level == NavigationReplanLevel::partialReplan)
                    ++metrics.partialRepairs;
                else if (replanned.level == NavigationReplanLevel::fullReplan)
                    ++metrics.fullReplans;
                ++metrics.successfulReplans;
                if (!logNavigation(metrics.simulationSeconds)) {
                    recordFailure(metrics, telemetry.error());
                    break;
                }
            } else if (!controller.hasPath()) {
                ++metrics.failedReplans;
                recordFailure(metrics, "replanning failed without fallback path");
                break;
            } else {
                ++metrics.failedReplans;
            }
        }

        if (step % scenario.telemetryStride == 0U) {
            TelemetryFrame frame;
            frame.step = step;
            frame.simulationTime = metrics.simulationSeconds;
            frame.physics = updated;
            frame.desiredVelocity = command.desiredVelocity;
            frame.agentHalfExtents = {scenario.agent.radius,
                                      scenario.agent.radius,
                                      scenario.agent.halfHeight + scenario.agent.radius};
            frame.obstacleHalfExtents = scenario.obstacle.halfExtents;
            frame.goalDistance = metrics.finalGoalDistance;
            frame.clearance = clearance;
            frame.obstacleSeparation = currentObstacleSeparation;
            frame.replans = metrics.replans;
            if (!telemetry.logFrame(frame)) {
                recordFailure(metrics, telemetry.error());
                break;
            }
        }

        if (!updated.finite() || updated.position.z < terrain.minimumHeight() - 3.0F) {
            metrics.physicsFinite = false;
            recordFailure(metrics, "agent left the valid physical world");
            break;
        }
        if (metrics.finalGoalDistance <= scenario.agent.goalTolerance) {
            metrics.reachedGoal = true;
            break;
        }
    }

    if (!metrics.reachedGoal) {
        recordFailure(metrics, "goal was not reached within the step budget");
    }
    if (!metrics.deterministic) {
        recordFailure(metrics, "deterministic replay diverged");
    }
    if (!metrics.oracleAgreement) {
        recordFailure(metrics, "cardinal reachability oracle found no route");
    }
    if (metrics.obstacleContacts != 0U) {
        recordFailure(metrics, "agent contacted the moving obstacle");
    }
    if (metrics.successfulReplans < scenario.expectations.minimumSuccessfulReplans) {
        recordFailure(metrics, "successful replan expectation was not met");
    }
    if (metrics.partialRepairs + metrics.fullReplans < scenario.expectations.minimumPathRepairs) {
        recordFailure(metrics, "dynamic path repair expectation was not met");
    }
    if (metrics.failedReplans > scenario.expectations.maximumFailedReplans) {
        recordFailure(metrics, "failed replan limit was exceeded");
    }
    if (metrics.obstacleContacts > scenario.expectations.maximumObstacleContacts) {
        recordFailure(metrics, "obstacle contact limit was exceeded");
    }
    if (metrics.minimumObstacleSeparation < scenario.expectations.minimumObstacleSeparation) {
        recordFailure(metrics, "minimum obstacle separation was violated");
    }
    if (metrics.minimumObservedClearance < scenario.expectations.minimumObservedClearance) {
        recordFailure(metrics, "minimum clearance expectation was not met");
    }
    if (metrics.initialQueryMilliseconds
        > static_cast<double>(scenario.maximumInitialQueryMilliseconds)) {
        recordFailure(metrics, "initial query exceeded its budget");
    }
    metrics.passed = metrics.failure.empty();
    metrics.wallClockMilliseconds =
        std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - wallClockStart)
            .count();
    if (!std::isfinite(metrics.minimumObservedClearance)) {
        metrics.minimumObservedClearance = 0.0F;
    }
    if (!std::isfinite(metrics.minimumObstacleSeparation)) {
        metrics.minimumObstacleSeparation = 0.0F;
    }

    static_cast<void>(telemetry.logEvent(metrics.passed ? "run_passed" : "run_failed",
                                         metrics.passed ? "all checks passed" : metrics.failure,
                                         metrics.simulationSeconds));
    if (!telemetry.close()) {
        recordFailure(metrics, telemetry.error());
        metrics.passed = false;
    }

    std::string writeError;
    const auto summary = summaryJson(scenario, metrics);
    if (!writeJson(options.outputDirectory / "summary.json", summary, writeError)) {
        std::cerr << "output_error: " << writeError << '\n';
        return 2;
    }
    std::cout << summary.dump() << '\n';
    return metrics.passed ? 0 : 1;
}

} // namespace beyond_the_stars::test_lab
