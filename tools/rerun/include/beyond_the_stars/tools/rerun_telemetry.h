#pragma once

#include <beyond_the_stars/navigation/foundation/navigation_types.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <span>
#include <string>

namespace beyond_the_stars::tools {

struct RerunColor {
    std::uint8_t red{};
    std::uint8_t green{};
    std::uint8_t blue{};
    std::uint8_t alpha{255};
};

struct RerunFrame {
    std::size_t step{};
    double simulationTime{};
    Vec3 agentPosition{};
    Vec3 agentHalfExtents{};
    Vec3 obstaclePosition{};
    Vec3 obstacleHalfExtents{};
    Vec3 velocity{};
    Vec3 desiredVelocity{};
    float goalDistance{};
    float clearance{};
    float obstacleSeparation{};
    std::size_t replans{};
};

class RerunTelemetry final {
public:
    RerunTelemetry();
    ~RerunTelemetry();
    RerunTelemetry(RerunTelemetry&&) noexcept;
    RerunTelemetry& operator=(RerunTelemetry&&) noexcept;
    RerunTelemetry(const RerunTelemetry&) = delete;
    RerunTelemetry& operator=(const RerunTelemetry&) = delete;

    [[nodiscard]] bool start(
        const std::filesystem::path& outputDirectory, bool live,
        bool spawnViewer, const std::string& recordingId);
    [[nodiscard]] bool logTerrain(
        std::span<const Vec3> vertices,
        std::span<const RerunColor> colors);
    [[nodiscard]] bool logPath(
        std::span<const Vec3> points, double simulationTime);
    [[nodiscard]] bool logTrajectory(
        std::span<const Vec3> points, double simulationTime);
    [[nodiscard]] bool logMotionEnvelope(
        Vec3 center, Vec3 halfExtents, double simulationTime);
    [[nodiscard]] bool logFrame(const RerunFrame& frame);
    [[nodiscard]] bool logEvent(
        const std::string& type, const std::string& message, double simulationTime);
    [[nodiscard]] bool flush();
    [[nodiscard]] bool close();
    [[nodiscard]] const std::string& error() const noexcept;

private:
    struct Implementation;
    std::unique_ptr<Implementation> implementation_;
};

} // namespace beyond_the_stars::tools
