#pragma once

#include <beyond_the_stars/navigation/foundation/navigation_types.h>

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace beyond_the_stars::test_lab {

struct StaticBoxSettings {
    Vec3 center{};
    Vec3 halfExtents{1.0F, 1.0F, 1.0F};
    Vec3 rotationDegrees{};

    [[nodiscard]] bool valid() const noexcept;
};

struct TerrainSettings {
    std::size_t resolution{65};
    float cellSize{1.0F};
    float baseHeight{};
    float amplitude{2.5F};
    float frequency{0.055F};
    std::size_t octaves{4};
    float persistence{0.5F};
    std::vector<StaticBoxSettings> staticBoxes;

    [[nodiscard]] bool valid() const noexcept;
};

struct AgentSettings {
    Vec3 start{-25.0F, -25.0F, 0.0F};
    Vec3 goal{25.0F, 25.0F, 0.0F};
    float radius{0.4F};
    float halfHeight{0.6F};
    float mass{80.0F};
    float gravityFactor{};
    float maximumSpeed{4.0F};
    float maximumAcceleration{14.0F};
    float goalTolerance{1.0F};
    float preferredClearanceMargin{0.25F};
    bool snapToTerrain{true};

    [[nodiscard]] bool valid() const noexcept;
};

struct ObstacleSettings {
    Vec3 center{};
    Vec3 halfExtents{1.0F, 2.5F, 1.5F};
    Vec3 travelAxis{0.0F, 1.0F, 0.0F};
    float travelDistance{8.0F};
    float periodSeconds{8.0F};
    float phaseFraction{};
    float predictionSeconds{};
    bool reserveMotionEnvelope{true};

    [[nodiscard]] bool valid() const noexcept;
};

struct ExpectationSettings {
    std::size_t minimumSuccessfulReplans{};
    std::size_t minimumPathRepairs{};
    std::size_t maximumFailedReplans{};
    std::size_t maximumObstacleContacts{};
    float minimumObservedClearance{};
    float minimumObstacleSeparation{0.1F};

    [[nodiscard]] bool valid() const noexcept;
};

struct Scenario {
    std::string name;
    std::uint64_t seed{42};
    float timeStep{1.0F / 60.0F};
    std::size_t maximumSteps{3'600};
    std::size_t telemetryStride{2};
    float navigationVoxelSize{0.75F};
    float replanIntervalSeconds{0.5F};
    float maximumInitialQueryMilliseconds{1'000.0F};
    TerrainSettings terrain;
    AgentSettings agent;
    ObstacleSettings obstacle;
    ExpectationSettings expectations;

    [[nodiscard]] bool valid() const noexcept;
};

struct ScenarioLoadResult {
    Scenario scenario;
    std::string error;

    [[nodiscard]] explicit operator bool() const noexcept {
        return error.empty() && scenario.valid();
    }
};

[[nodiscard]] ScenarioLoadResult loadScenario(
    const std::filesystem::path& path);

} // namespace beyond_the_stars::test_lab
