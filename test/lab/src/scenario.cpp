#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/test_lab/geometry/box.h>
#include <rgn/test_lab/scenario.h>

#include <algorithm>
#include <cmath>
#include <exception>
#include <filesystem>
#include <fstream>
#include <utility>

#include <nlohmann/json.hpp>
#include <nlohmann/json_fwd.hpp>

namespace rgn::test_lab {
namespace {

Vec3 vector(const nlohmann::json& value) {
    if (!value.is_array() || value.size() != 3)
        throw nlohmann::json::type_error::create(302, "expected a three-component vector", &value);
    return {value.at(0).get<float>(), value.at(1).get<float>(), value.at(2).get<float>()};
}

template <typename Value>
void read(const nlohmann::json& source, const char* key, Value& destination) {
    if (source.contains(key))
        destination = source.at(key).get<Value>();
}

} // namespace

bool TerrainSettings::valid() const noexcept {
    return resolution >= 9 && resolution <= 513 && cellSize > 0.0F && std::isfinite(cellSize)
           && std::isfinite(baseHeight) && amplitude >= 0.0F && std::isfinite(amplitude)
           && frequency > 0.0F && std::isfinite(frequency) && octaves > 0 && octaves <= 12
           && persistence > 0.0F && persistence <= 1.0F && staticBoxes.size() <= 512U
           && std::all_of(staticBoxes.begin(), staticBoxes.end(), [](const StaticBoxSettings& box) {
                  return box.valid();
              });
}

bool AgentSettings::valid() const noexcept {
    return start.finite() && goal.finite() && radius > 0.0F && halfHeight >= 0.0F && mass > 0.0F
           && std::isfinite(radius) && std::isfinite(halfHeight) && std::isfinite(mass)
           && gravityFactor >= 0.0F && gravityFactor <= 4.0F && std::isfinite(gravityFactor)
           && maximumSpeed > 0.0F && maximumAcceleration > 0.0F && goalTolerance > 0.0F
           && std::isfinite(maximumSpeed) && std::isfinite(maximumAcceleration)
           && std::isfinite(goalTolerance)
           && std::isfinite(preferredClearanceMargin) && preferredClearanceMargin >= 0.0F;
}

bool ObstacleSettings::valid() const noexcept {
    return center.finite() && halfExtents.finite() && halfExtents.x > 0.0F && halfExtents.y > 0.0F
           && halfExtents.z > 0.0F && travelAxis.finite() && travelAxis.lengthSquared() > 0.5F
           && travelDistance >= 0.0F && std::isfinite(travelDistance)
           && periodSeconds > 0.0F && std::isfinite(periodSeconds) && std::isfinite(phaseFraction)
           && phaseFraction >= 0.0F && phaseFraction < 1.0F && std::isfinite(predictionSeconds)
           && predictionSeconds >= 0.0F && predictionSeconds <= periodSeconds;
}

bool ExpectationSettings::valid() const noexcept {
    return std::isfinite(minimumObservedClearance) && minimumObservedClearance >= 0.0F
           && std::isfinite(minimumObstacleSeparation) && minimumObstacleSeparation >= 0.0F;
}

bool Scenario::valid() const noexcept {
    return !name.empty() && std::isfinite(timeStep) && timeStep > 0.0F && timeStep <= 0.1F
           && maximumSteps > 0 && telemetryStride > 0 && navigationVoxelSize > 0.0F
           && replanIntervalSeconds > 0.0F && maximumInitialQueryMilliseconds > 0.0F
           && std::isfinite(navigationVoxelSize) && std::isfinite(replanIntervalSeconds)
           && std::isfinite(maximumInitialQueryMilliseconds)
           && terrain.valid() && agent.valid() && obstacle.valid() && expectations.valid();
}

ScenarioLoadResult loadScenario(const std::filesystem::path& path) {
    try {
        std::ifstream input(path);
        if (!input)
            return {{}, "cannot open scenario: " + path.string()};
        const nlohmann::json document = nlohmann::json::parse(input);
        Scenario result;
        result.name = document.at("name").get<std::string>();
        read(document, "seed", result.seed);
        read(document, "time_step", result.timeStep);
        read(document, "maximum_steps", result.maximumSteps);
        read(document, "telemetry_stride", result.telemetryStride);
        read(document, "navigation_voxel_size", result.navigationVoxelSize);
        read(document, "replan_interval_seconds", result.replanIntervalSeconds);
        read(
            document, "maximum_initial_query_milliseconds", result.maximumInitialQueryMilliseconds);

        const auto& terrain = document.at("terrain");
        read(terrain, "resolution", result.terrain.resolution);
        read(terrain, "cell_size", result.terrain.cellSize);
        read(terrain, "base_height", result.terrain.baseHeight);
        read(terrain, "amplitude", result.terrain.amplitude);
        read(terrain, "frequency", result.terrain.frequency);
        read(terrain, "octaves", result.terrain.octaves);
        read(terrain, "persistence", result.terrain.persistence);
        if (terrain.contains("static_boxes")) {
            for (const auto& source : terrain.at("static_boxes")) {
                StaticBoxSettings box;
                if (source.contains("center"))
                    box.center = vector(source.at("center"));
                if (source.contains("half_extents"))
                    box.halfExtents = vector(source.at("half_extents"));
                if (source.contains("rotation_degrees")) {
                    box.rotationDegrees = vector(source.at("rotation_degrees"));
                }
                result.terrain.staticBoxes.push_back(box);
            }
        }

        const auto& agent = document.at("agent");
        if (agent.contains("start"))
            result.agent.start = vector(agent.at("start"));
        if (agent.contains("goal"))
            result.agent.goal = vector(agent.at("goal"));
        read(agent, "radius", result.agent.radius);
        read(agent, "half_height", result.agent.halfHeight);
        read(agent, "mass", result.agent.mass);
        read(agent, "gravity_factor", result.agent.gravityFactor);
        read(agent, "maximum_speed", result.agent.maximumSpeed);
        read(agent, "maximum_acceleration", result.agent.maximumAcceleration);
        read(agent, "goal_tolerance", result.agent.goalTolerance);
        read(agent, "preferred_clearance_margin", result.agent.preferredClearanceMargin);
        read(agent, "snap_to_terrain", result.agent.snapToTerrain);

        const auto& obstacle = document.at("obstacle");
        if (obstacle.contains("center"))
            result.obstacle.center = vector(obstacle.at("center"));
        if (obstacle.contains("half_extents"))
            result.obstacle.halfExtents = vector(obstacle.at("half_extents"));
        if (obstacle.contains("travel_axis"))
            result.obstacle.travelAxis = vector(obstacle.at("travel_axis"));
        read(obstacle, "travel_distance", result.obstacle.travelDistance);
        read(obstacle, "period_seconds", result.obstacle.periodSeconds);
        read(obstacle, "phase_fraction", result.obstacle.phaseFraction);
        read(obstacle, "prediction_seconds", result.obstacle.predictionSeconds);
        read(obstacle, "reserve_motion_envelope", result.obstacle.reserveMotionEnvelope);

        if (document.contains("expectations")) {
            const auto& expectations = document.at("expectations");
            read(expectations,
                 "minimum_successful_replans",
                 result.expectations.minimumSuccessfulReplans);
            read(expectations, "minimum_path_repairs", result.expectations.minimumPathRepairs);
            read(expectations, "maximum_failed_replans", result.expectations.maximumFailedReplans);
            read(expectations,
                 "maximum_obstacle_contacts",
                 result.expectations.maximumObstacleContacts);
            read(expectations,
                 "minimum_observed_clearance",
                 result.expectations.minimumObservedClearance);
            read(expectations,
                 "minimum_obstacle_separation",
                 result.expectations.minimumObstacleSeparation);
        }

        if (!result.valid())
            return {{}, "scenario values violate the schema"};
        return {std::move(result), {}};
    } catch (const std::exception& exception) {
        return {{}, std::string{"invalid scenario: "} + exception.what()};
    }
}

} // namespace rgn::test_lab
