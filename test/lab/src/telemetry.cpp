#include <beyond_the_stars/motion/trajectory/navigation_trajectory.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/test_lab/telemetry.h>
#include <beyond_the_stars/test_lab/terrain.h>

#include <cmath>
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <memory>
#include <string>
#include <system_error>

#include <nlohmann/json.hpp> // IWYU pragma: keep
#include <nlohmann/json_fwd.hpp>

namespace beyond_the_stars::test_lab {
namespace {

[[nodiscard]] nlohmann::json vectorJson(Vec3 value) {
    return {{"x", value.x}, {"y", value.y}, {"z", value.z}};
}

} // namespace

struct Telemetry::Implementation {
    std::ofstream events;
    std::ofstream frames;
    std::ofstream geometry;
    std::string error;
    bool started{};
    bool closed{};

    [[nodiscard]] bool writeGeometry(const nlohmann::json& record) {
        geometry << record.dump() << '\n';
        if (!geometry) {
            error = "cannot write geometry.ndjson";
            return false;
        }
        return true;
    }
};

Telemetry::Telemetry() : implementation_(std::make_unique<Implementation>()) {}

Telemetry::~Telemetry() = default;
Telemetry::Telemetry(Telemetry&&) noexcept = default;
Telemetry& Telemetry::operator=(Telemetry&&) noexcept = default;

bool Telemetry::start(const std::filesystem::path& outputDirectory) {
    auto& implementation = *implementation_;
    std::error_code filesystemError;
    std::filesystem::create_directories(outputDirectory, filesystemError);
    if (filesystemError) {
        implementation.error =
            "cannot create telemetry output directory: " + filesystemError.message();
        return false;
    }
    implementation.events.open(outputDirectory / "events.ndjson");
    implementation.frames.open(outputDirectory / "frames.ndjson");
    implementation.geometry.open(outputDirectory / "geometry.ndjson");
    if (!implementation.events || !implementation.frames || !implementation.geometry) {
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
    auto triangles = nlohmann::json::array();
    for (const auto& triangle : terrain.geometry().triangles()) {
        triangles.push_back(
            {vectorJson(triangle.a), vectorJson(triangle.b), vectorJson(triangle.c)});
    }
    return implementation.writeGeometry({{"type", "terrain"}, {"triangles", triangles}});
}

bool Telemetry::logPath(const Path& path, double simulationTime) {
    auto& implementation = *implementation_;
    if (!implementation.started || path.empty()) {
        implementation.error = "cannot log an empty path";
        return false;
    }
    auto points = nlohmann::json::array();
    for (const auto& point : path.points)
        points.push_back(vectorJson(point.position));
    return implementation.writeGeometry(
        {{"type", "path"}, {"simulation_time", simulationTime}, {"points", points}});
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
    auto points = nlohmann::json::array();
    for (std::size_t index = 0; index < intermediateSampleCount; ++index) {
        const auto sample = trajectory.sample(static_cast<float>(index) * spacing);
        if (!sample) {
            implementation.error = "cannot sample navigation trajectory";
            return false;
        }
        points.push_back(vectorJson(sample->position));
    }
    const auto end = trajectory.sample(trajectoryLength);
    if (!end) {
        implementation.error = "cannot sample navigation trajectory end";
        return false;
    }
    points.push_back(vectorJson(end->position));
    return implementation.writeGeometry(
        {{"type", "trajectory"}, {"simulation_time", simulationTime}, {"points", points}});
}

bool Telemetry::logMotionEnvelope(Vec3 center, Vec3 halfExtents, double simulationTime) {
    auto& implementation = *implementation_;
    if (!implementation.started || !center.finite() || !halfExtents.finite()
        || halfExtents.x <= 0.0F || halfExtents.y <= 0.0F || halfExtents.z <= 0.0F) {
        implementation.error = "cannot log an invalid motion envelope";
        return false;
    }
    return implementation.writeGeometry({{"type", "motion_envelope"},
                                         {"simulation_time", simulationTime},
                                         {"center", vectorJson(center)},
                                         {"half_extents", vectorJson(halfExtents)}});
}

bool Telemetry::logFrame(const TelemetryFrame& frame) {
    auto& implementation = *implementation_;
    if (!implementation.started || !frame.physics.finite() || !frame.desiredVelocity.finite()) {
        implementation.error = "cannot log an invalid telemetry frame";
        return false;
    }
    implementation.frames
        << nlohmann::json{{"step", frame.step},
                          {"simulation_time", frame.simulationTime},
                          {"position", vectorJson(frame.physics.position)},
                          {"agent_half_extents", vectorJson(frame.agentHalfExtents)},
                          {"obstacle_half_extents", vectorJson(frame.obstacleHalfExtents)},
                          {"velocity", vectorJson(frame.physics.velocity)},
                          {"desired_velocity", vectorJson(frame.desiredVelocity)},
                          {"obstacle_position", vectorJson(frame.physics.obstaclePosition)},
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
    return true;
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
    return true;
}

bool Telemetry::flush() {
    auto& implementation = *implementation_;
    if (!implementation.started || implementation.closed) {
        implementation.error = "telemetry is not open";
        return false;
    }
    implementation.events.flush();
    implementation.frames.flush();
    implementation.geometry.flush();
    if (!implementation.events || !implementation.frames || !implementation.geometry) {
        implementation.error = "cannot flush telemetry text streams";
        return false;
    }
    return true;
}

bool Telemetry::close() {
    auto& implementation = *implementation_;
    if (!implementation.started || implementation.closed)
        return implementation.error.empty();
    implementation.events.close();
    implementation.frames.close();
    implementation.geometry.close();
    implementation.closed = true;
    if (!implementation.events || !implementation.frames || !implementation.geometry) {
        implementation.error = "cannot close telemetry text streams";
        return false;
    }
    return implementation.error.empty();
}

const std::string& Telemetry::error() const noexcept {
    return implementation_->error;
}

} // namespace beyond_the_stars::test_lab
