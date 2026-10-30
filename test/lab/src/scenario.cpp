#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/test_lab/geometry/box.h>
#include <rgn/test_lab/scenario.h>
#include <rgn/test_lab/io/scenario_keys.h>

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
           && std::isfinite(preferredClearanceMargin) && preferredClearanceMargin >= 0.0F
           && std::isfinite(linearDamping) && linearDamping >= 0.0F
           && std::isfinite(maximumLinearVelocity) && maximumLinearVelocity >= 0.0F;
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
           && terrain.valid() && agent.valid() && obstacle.valid() && expectations.valid()
           && gravity.finite();
}

ScenarioLoadResult loadScenario(const std::filesystem::path& path) {
    try {
        std::ifstream input(path);
        if (!input)
            return {{}, "cannot open scenario: " + path.string()};
        const nlohmann::json document = nlohmann::json::parse(input);
        Scenario result;
        result.name = document.at(scenario_keys::name).get<std::string>();
        read(document, scenario_keys::seed, result.seed);
        read(document, scenario_keys::timeStep, result.timeStep);
        if (document.contains(scenario_keys::gravity))
            result.gravity = vector(document.at(scenario_keys::gravity));
        read(document, scenario_keys::maximumSteps, result.maximumSteps);
        read(document, scenario_keys::telemetryStride, result.telemetryStride);
        read(document, scenario_keys::navigationVoxelSize, result.navigationVoxelSize);
        read(document, scenario_keys::replanIntervalSeconds, result.replanIntervalSeconds);
        read(
            document, scenario_keys::maximumInitialQueryMilliseconds, result.maximumInitialQueryMilliseconds);

        const auto& terrain = document.at(scenario_keys::terrain);
        read(terrain, scenario_keys::resolution, result.terrain.resolution);
        read(terrain, scenario_keys::cellSize, result.terrain.cellSize);
        read(terrain, scenario_keys::baseHeight, result.terrain.baseHeight);
        read(terrain, scenario_keys::amplitude, result.terrain.amplitude);
        read(terrain, scenario_keys::frequency, result.terrain.frequency);
        read(terrain, scenario_keys::octaves, result.terrain.octaves);
        read(terrain, scenario_keys::persistence, result.terrain.persistence);
        if (terrain.contains(scenario_keys::staticBoxes)) {
            for (const auto& source : terrain.at(scenario_keys::staticBoxes)) {
                StaticBoxSettings box;
                if (source.contains(scenario_keys::center))
                    box.center = vector(source.at(scenario_keys::center));
                if (source.contains(scenario_keys::halfExtents))
                    box.halfExtents = vector(source.at(scenario_keys::halfExtents));
                if (source.contains(scenario_keys::rotationDegrees)) {
                    box.rotationDegrees = vector(source.at(scenario_keys::rotationDegrees));
                }
                result.terrain.staticBoxes.push_back(box);
            }
        }

        const auto& agent = document.at(scenario_keys::agent);
        if (agent.contains(scenario_keys::start))
            result.agent.start = vector(agent.at(scenario_keys::start));
        if (agent.contains(scenario_keys::goal))
            result.agent.goal = vector(agent.at(scenario_keys::goal));
        read(agent, scenario_keys::radius, result.agent.radius);
        read(agent, scenario_keys::halfHeight, result.agent.halfHeight);
        read(agent, scenario_keys::mass, result.agent.mass);
        read(agent, scenario_keys::gravityFactor, result.agent.gravityFactor);
        read(agent, scenario_keys::maximumSpeed, result.agent.maximumSpeed);
        read(agent, scenario_keys::maximumAcceleration, result.agent.maximumAcceleration);
        read(agent, scenario_keys::goalTolerance, result.agent.goalTolerance);
        read(agent, scenario_keys::preferredClearanceMargin, result.agent.preferredClearanceMargin);
        read(agent, scenario_keys::snapToTerrain, result.agent.snapToTerrain);
        read(agent, scenario_keys::linearDamping, result.agent.linearDamping);
        read(agent, scenario_keys::maximumLinearVelocity, result.agent.maximumLinearVelocity);

        const auto& obstacle = document.at(scenario_keys::obstacle);
        if (obstacle.contains(scenario_keys::center))
            result.obstacle.center = vector(obstacle.at(scenario_keys::center));
        if (obstacle.contains(scenario_keys::halfExtents))
            result.obstacle.halfExtents = vector(obstacle.at(scenario_keys::halfExtents));
        if (obstacle.contains(scenario_keys::travelAxis))
            result.obstacle.travelAxis = vector(obstacle.at(scenario_keys::travelAxis));
        read(obstacle, scenario_keys::travelDistance, result.obstacle.travelDistance);
        read(obstacle, scenario_keys::periodSeconds, result.obstacle.periodSeconds);
        read(obstacle, scenario_keys::phaseFraction, result.obstacle.phaseFraction);
        read(obstacle, scenario_keys::predictionSeconds, result.obstacle.predictionSeconds);
        read(obstacle, scenario_keys::reserveMotionEnvelope, result.obstacle.reserveMotionEnvelope);

        if (document.contains(scenario_keys::expectations)) {
            const auto& expectations = document.at(scenario_keys::expectations);
            read(expectations,
                 scenario_keys::minimumSuccessfulReplans,
                 result.expectations.minimumSuccessfulReplans);
            read(expectations, scenario_keys::minimumPathRepairs, result.expectations.minimumPathRepairs);
            read(expectations, scenario_keys::maximumFailedReplans, result.expectations.maximumFailedReplans);
            read(expectations,
                 scenario_keys::maximumObstacleContacts,
                 result.expectations.maximumObstacleContacts);
            read(expectations,
                 scenario_keys::minimumObservedClearance,
                 result.expectations.minimumObservedClearance);
            read(expectations,
                 scenario_keys::minimumObstacleSeparation,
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
