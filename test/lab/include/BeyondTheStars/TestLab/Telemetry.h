#pragma once

#include <BeyondTheStars/Navigation/Pathfinding/Core/NavigationPathingTypes.h>
#include <BeyondTheStars/TestLab/PhysicsWorld.h>

#include <cstddef>
#include <filesystem>
#include <memory>
#include <string>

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

    [[nodiscard]] bool start(
        const std::filesystem::path& outputDirectory, bool live);
    [[nodiscard]] bool logTerrain(const Terrain& terrain);
    [[nodiscard]] bool logMotionEnvelope(
        Vec3 center, Vec3 halfExtents, double simulationTime = 0.0);
    [[nodiscard]] bool logPath(const Path& path, double simulationTime);
    [[nodiscard]] bool logFrame(const TelemetryFrame& frame);
    [[nodiscard]] bool logEvent(
        std::string type, std::string message, double simulationTime);
    [[nodiscard]] bool close();
    [[nodiscard]] std::uint16_t livePort() const noexcept;
    [[nodiscard]] const std::string& error() const noexcept;

private:
    struct Implementation;
    std::unique_ptr<Implementation> implementation_;
};

} // namespace beyond_the_stars::test_lab
