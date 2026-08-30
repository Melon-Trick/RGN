#pragma once

#include <beyond_the_stars/navigation/pathfinding/core/navigation_pathing_types.h>
#include <beyond_the_stars/test_lab/physics_world.h>

#include <cstddef>
#include <filesystem>
#include <memory>
#include <string>

namespace beyond_the_stars {
class NavigationTrajectory;
}

namespace beyond_the_stars::test_lab {

class Terrain;

struct TelemetryFrame {
    std::size_t step{};
    double simulationTime{};
    PhysicsState physics;
    Vec3 desiredVelocity{};
    Vec3 agentHalfExtents{};
    Vec3 obstacleHalfExtents{};
    float goalDistance{};
    float clearance{};
    float obstacleSeparation{};
    std::size_t replans{};
};

class Telemetry final {
public:
    Telemetry();
    ~Telemetry();
    Telemetry(Telemetry&&) noexcept;
    Telemetry& operator=(Telemetry&&) noexcept;
    Telemetry(const Telemetry&) = delete;
    Telemetry& operator=(const Telemetry&) = delete;

    [[nodiscard]] bool start(const std::filesystem::path& outputDirectory,
                             bool live,
                             bool spawnViewer,
                             const std::string& recordingId);
    [[nodiscard]] bool logTerrain(const Terrain& terrain);
    [[nodiscard]] bool
    logMotionEnvelope(Vec3 center, Vec3 halfExtents, double simulationTime = 0.0);
    [[nodiscard]] bool logPath(const Path& path, double simulationTime);
    [[nodiscard]] bool logTrajectory(const NavigationTrajectory& trajectory, double simulationTime);
    [[nodiscard]] bool logFrame(const TelemetryFrame& frame);
    [[nodiscard]] bool
    logEvent(const std::string& type, const std::string& message, double simulationTime);
    [[nodiscard]] bool flush();
    [[nodiscard]] bool close();
    [[nodiscard]] const std::string& error() const noexcept;

private:
    struct Implementation;
    std::unique_ptr<Implementation> implementation_;
};

} // namespace beyond_the_stars::test_lab
