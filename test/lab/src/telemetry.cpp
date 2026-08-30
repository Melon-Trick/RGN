#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/pathfinding/core/navigation_pathing_types.h>
#include <beyond_the_stars/navigation/trajectory/navigation_trajectory.h>
#include <beyond_the_stars/test_lab/telemetry.h>
#include <beyond_the_stars/test_lab/terrain.h>
#include <beyond_the_stars/tools/rerun_telemetry.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <memory>
#include <string>
#include <system_error>
#include <vector>

#include <nlohmann/json.hpp> // IWYU pragma: keep
#include <nlohmann/json_fwd.hpp>

namespace beyond_the_stars::test_lab {
namespace {

[[nodiscard]] nlohmann::json vectorJson(Vec3 value) {
    return {{"x", value.x}, {"y", value.y}, {"z", value.z}};
}

} // namespace

struct Telemetry::Implementation {
    tools::RerunTelemetry viewer;
    std::ofstream events;
    std::ofstream frames;
    std::string error;
    bool started{};
    bool closed{};

    [[nodiscard]] bool viewerResult(bool result) {
        if (result)
            return true;
        error = viewer.error();
        return false;
    }
};

Telemetry::Telemetry() : implementation_(std::make_unique<Implementation>()) {}

Telemetry::~Telemetry() = default;
Telemetry::Telemetry(Telemetry&&) noexcept = default;
Telemetry& Telemetry::operator=(Telemetry&&) noexcept = default;

bool Telemetry::start(const std::filesystem::path& outputDirectory,
                      bool live,
                      bool spawnViewer,
                      const std::string& recordingId) {
    auto& implementation = *implementation_;
    std::error_code filesystemError;
    std::filesystem::create_directories(outputDirectory, filesystemError);
    if (filesystemError) {
        implementation.error =
            "cannot create telemetry output directory: " + filesystemError.message();
        return false;
    }
    // Foxglove was replaced by Rerun. Remove only its legacy artifact so a
    // reused laboratory output directory cannot advertise stale telemetry.
    std::filesystem::remove(outputDirectory / "telemetry.mcap", filesystemError);
    if (filesystemError) {
        implementation.error =
            "cannot remove legacy telemetry artifact: " + filesystemError.message();
        return false;
    }
    if (!implementation.viewerResult(
            implementation.viewer.start(outputDirectory, live, spawnViewer, recordingId))) {
        return false;
    }
    // A live sink may spawn a detached viewer process. Open the laboratory
    // streams afterwards so the child cannot inherit their file handles.
    implementation.events.open(outputDirectory / "events.ndjson");
    implementation.frames.open(outputDirectory / "frames.ndjson");
    if (!implementation.events || !implementation.frames) {
        implementation.error = "cannot create telemetry text streams";
        return false;
    }
    implementation.started = true;
    return true;
}

bool Telemetry::logTerrain(const Terrain& terrain) {
    auto& implementation = *implementation_;
    if (!implementation.started || !terrain.valid()) {
        implementation.error = "cannot log an invalid terrain";
        return false;
    }
    const auto heightSpan = std::max(terrain.maximumHeight() - terrain.minimumHeight(), 1.0e-4F);
    std::vector<Vec3> vertices;
    std::vector<tools::RerunColor> colors;
    vertices.reserve(terrain.geometry().triangles().size() * 3U);
    colors.reserve(terrain.geometry().triangles().size() * 3U);
    for (const auto& triangle : terrain.geometry().triangles()) {
        for (const Vec3 vertex : {triangle.a, triangle.b, triangle.c}) {
            const auto normalizedHeight =
                std::clamp((vertex.z - terrain.minimumHeight()) / heightSpan, 0.0F, 1.0F);
            vertices.push_back(vertex);
            colors.push_back({static_cast<std::uint8_t>(25.0F + 72.0F * normalizedHeight),
                              static_cast<std::uint8_t>(76.0F + 115.0F * normalizedHeight),
                              static_cast<std::uint8_t>(41.0F + 31.0F * normalizedHeight),
                              static_cast<std::uint8_t>(normalizedHeight > 0.82F ? 55U : 255U)});
        }
    }
    return implementation.viewerResult(implementation.viewer.logTerrain(vertices, colors));
}

bool Telemetry::logPath(const Path& path, double simulationTime) {
    auto& implementation = *implementation_;
    if (!implementation.started || path.empty()) {
        implementation.error = "cannot log an empty path";
        return false;
    }
    std::vector<Vec3> points;
    points.reserve(path.points.size());
    for (const auto& point : path.points)
        points.push_back(point.position);
    return implementation.viewerResult(implementation.viewer.logPath(points, simulationTime));
}

bool Telemetry::logTrajectory(const NavigationTrajectory& trajectory, double simulationTime) {
    auto& implementation = *implementation_;
    if (!implementation.started || !trajectory.valid()) {
        implementation.error = "cannot log an invalid trajectory";
        return false;
    }
    constexpr float spacing = 0.25F;
    const float trajectoryLength = trajectory.length();
    const std::size_t intermediateSampleCount =
        static_cast<std::size_t>(std::ceil(trajectoryLength / spacing));
    std::vector<Vec3> points;
    points.reserve(intermediateSampleCount + 1U);
    for (std::size_t index = 0; index < intermediateSampleCount; ++index) {
        const auto sample = trajectory.sample(static_cast<float>(index) * spacing);
        if (!sample) {
            implementation.error = "cannot sample navigation trajectory";
            return false;
        }
        points.push_back(sample->position);
    }
    const auto end = trajectory.sample(trajectoryLength);
    if (!end) {
        implementation.error = "cannot sample navigation trajectory end";
        return false;
    }
    points.push_back(end->position);
    return implementation.viewerResult(implementation.viewer.logTrajectory(points, simulationTime));
}

bool Telemetry::logMotionEnvelope(Vec3 center, Vec3 halfExtents, double simulationTime) {
    auto& implementation = *implementation_;
    if (!implementation.started || !center.finite() || !halfExtents.finite()
        || halfExtents.x <= 0.0F || halfExtents.y <= 0.0F || halfExtents.z <= 0.0F) {
        implementation.error = "cannot log an invalid motion envelope";
        return false;
    }
    return implementation.viewerResult(
        implementation.viewer.logMotionEnvelope(center, halfExtents, simulationTime));
}

bool Telemetry::logFrame(const TelemetryFrame& frame) {
    auto& implementation = *implementation_;
    if (!implementation.started || !frame.physics.finite() || !frame.desiredVelocity.finite()) {
        implementation.error = "cannot log an invalid telemetry frame";
        return false;
    }
    implementation.frames << nlohmann::json{{"step", frame.step},
                                            {"simulation_time", frame.simulationTime},
                                            {"position", vectorJson(frame.physics.position)},
                                            {"velocity", vectorJson(frame.physics.velocity)},
                                            {"desired_velocity", vectorJson(frame.desiredVelocity)},
                                            {"obstacle_position",
                                             vectorJson(frame.physics.obstaclePosition)},
                                            {"goal_distance", frame.goalDistance},
                                            {"clearance", frame.clearance},
                                            {"obstacle_separation", frame.obstacleSeparation},
                                            {"replans", frame.replans},
                                            {"obstacle_contacts", frame.physics.obstacleContacts}}
                                 .dump()
                          << '\n';
    if (!implementation.frames) {
        implementation.error = "cannot write frames.ndjson";
        return false;
    }
    tools::RerunFrame viewerFrame;
    viewerFrame.step = frame.step;
    viewerFrame.simulationTime = frame.simulationTime;
    viewerFrame.agentPosition = frame.physics.position;
    viewerFrame.agentHalfExtents = frame.agentHalfExtents;
    viewerFrame.obstaclePosition = frame.physics.obstaclePosition;
    viewerFrame.obstacleHalfExtents = frame.obstacleHalfExtents;
    viewerFrame.velocity = frame.physics.velocity;
    viewerFrame.desiredVelocity = frame.desiredVelocity;
    viewerFrame.goalDistance = frame.goalDistance;
    viewerFrame.clearance = frame.clearance;
    viewerFrame.obstacleSeparation = frame.obstacleSeparation;
    viewerFrame.replans = frame.replans;
    return implementation.viewerResult(implementation.viewer.logFrame(viewerFrame));
}

bool Telemetry::logEvent(const std::string& type,
                         const std::string& message,
                         double simulationTime) {
    auto& implementation = *implementation_;
    if (!implementation.started || implementation.closed) {
        implementation.error = "telemetry is not open";
        return false;
    }
    implementation.events << nlohmann::json{{"type", type},
                                            {"message", message},
                                            {"simulation_time", simulationTime}}
                                 .dump()
                          << '\n';
    if (!implementation.events) {
        implementation.error = "cannot write events.ndjson";
        return false;
    }
    return implementation.viewerResult(
        implementation.viewer.logEvent(type, message, simulationTime));
}

bool Telemetry::flush() {
    auto& implementation = *implementation_;
    if (!implementation.started || implementation.closed) {
        implementation.error = "telemetry is not open";
        return false;
    }
    implementation.events.flush();
    implementation.frames.flush();
    if (!implementation.events || !implementation.frames) {
        implementation.error = "cannot flush telemetry text streams";
        return false;
    }
    return implementation.viewerResult(implementation.viewer.flush());
}

bool Telemetry::close() {
    auto& implementation = *implementation_;
    if (!implementation.started || implementation.closed)
        return implementation.error.empty();
    implementation.events.close();
    implementation.frames.close();
    implementation.closed = true;
    return implementation.viewerResult(implementation.viewer.close());
}

const std::string& Telemetry::error() const noexcept {
    return implementation_->error;
}

} // namespace beyond_the_stars::test_lab
