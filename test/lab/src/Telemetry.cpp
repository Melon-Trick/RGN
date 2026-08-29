#include <BeyondTheStars/TestLab/Telemetry.h>

#include <BeyondTheStars/TestLab/Terrain.h>

#include <foxglove/channel.hpp>
#include <foxglove/error.hpp>
#include <foxglove/mcap.hpp>
#include <foxglove/messages.hpp>
#include <foxglove/schema.hpp>
#include <foxglove/websocket.hpp>
#include <nlohmann/json.hpp>

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <fstream>
#include <memory>
#include <optional>
#include <string>
#include <utility>

namespace beyond_the_stars::test_lab {
namespace {

namespace messages = foxglove::messages;

constexpr auto metricsSchema = R"json({
  "$schema": "https://json-schema.org/draft/2020-12/schema",
  "type": "object",
  "required": ["step", "simulation_time", "position", "velocity", "goal_distance", "clearance"],
  "properties": {
    "step": {"type": "integer"},
    "simulation_time": {"type": "number"},
    "position": {"$ref": "#/$defs/vector"},
    "velocity": {"$ref": "#/$defs/vector"},
    "desired_velocity": {"$ref": "#/$defs/vector"},
    "goal_distance": {"type": "number"},
    "clearance": {"type": "number"},
    "replans": {"type": "integer"},
    "obstacle_contacts": {"type": "integer"}
  },
  "$defs": {
    "vector": {
      "type": "object",
      "required": ["x", "y", "z"],
      "properties": {
        "x": {"type": "number"},
        "y": {"type": "number"},
        "z": {"type": "number"}
      }
    }
  }
})json";

[[nodiscard]] nlohmann::json vectorJson(Vec3 value) {
    return {{"x", value.x}, {"y", value.y}, {"z", value.z}};
}

[[nodiscard]] messages::Point3 point(Vec3 value) noexcept {
    return {value.x, value.y, value.z};
}

[[nodiscard]] messages::Pose pose(Vec3 value) {
    messages::Pose result;
    result.position = messages::Vector3{value.x, value.y, value.z};
    result.orientation = messages::Quaternion{0.0, 0.0, 0.0, 1.0};
    return result;
}

[[nodiscard]] std::uint64_t epochNanoseconds() noexcept {
    return static_cast<std::uint64_t>(
        std::chrono::duration_cast<std::chrono::nanoseconds>(
            std::chrono::system_clock::now().time_since_epoch()).count());
}

} // namespace

struct Telemetry::Implementation {
    std::optional<foxglove::McapWriter> writer;
    std::optional<foxglove::WebSocketServer> server;
    std::optional<foxglove::RawChannel> metrics;
    std::optional<messages::SceneUpdateChannel> scene;
    std::ofstream events;
    std::ofstream frames;
    std::uint64_t startTime{};
    std::string error;
    bool started{};
    bool closed{};

    [[nodiscard]] std::uint64_t logTime(double simulationTime) const noexcept {
        return startTime + static_cast<std::uint64_t>(
            simulationTime * 1'000'000'000.0);
    }

    [[nodiscard]] bool fail(foxglove::FoxgloveError value, const char* action) {
        error = std::string(action) + ": " + foxglove::strerror(value);
        return false;
    }
};

Telemetry::Telemetry()
    : implementation_(std::make_unique<Implementation>()) {}

Telemetry::~Telemetry() = default;
Telemetry::Telemetry(Telemetry&&) noexcept = default;
Telemetry& Telemetry::operator=(Telemetry&&) noexcept = default;

bool Telemetry::start(
    const std::filesystem::path& outputDirectory, bool live) {
    auto& implementation = *implementation_;
    std::error_code filesystemError;
    std::filesystem::create_directories(outputDirectory, filesystemError);
    if (filesystemError) {
        implementation.error = "cannot create telemetry output directory: " +
            filesystemError.message();
        return false;
    }

    const auto mcapPath = outputDirectory / "telemetry.mcap";
    const auto mcapPathString = mcapPath.string();
    foxglove::McapWriterOptions writerOptions;
    writerOptions.path = mcapPathString;
    writerOptions.truncate = true;
    auto writer = foxglove::McapWriter::create(writerOptions);
    if (!writer.has_value()) {
        return implementation.fail(writer.error(), "cannot create MCAP writer");
    }
    implementation.writer.emplace(std::move(writer.value()));

    if (live) {
        foxglove::WebSocketServerOptions serverOptions;
        serverOptions.name = "BeyondTheStars validation laboratory";
        serverOptions.host = "127.0.0.1";
        serverOptions.port = 8765;
        auto server = foxglove::WebSocketServer::create(std::move(serverOptions));
        if (!server.has_value()) {
            return implementation.fail(
                server.error(), "cannot start Foxglove server");
        }
        implementation.server.emplace(std::move(server.value()));
    }

    foxglove::Schema schema;
    schema.encoding = "jsonschema";
    schema.data = reinterpret_cast<const std::byte*>(metricsSchema);
    schema.data_len = std::char_traits<char>::length(metricsSchema);
    auto metrics = foxglove::RawChannel::create(
        "/beyond_the_stars/metrics", "json", std::move(schema));
    if (!metrics.has_value()) {
        return implementation.fail(
            metrics.error(), "cannot create metrics channel");
    }
    implementation.metrics.emplace(std::move(metrics.value()));

    auto scene = messages::SceneUpdateChannel::create(
        "/beyond_the_stars/scene");
    if (!scene.has_value()) {
        return implementation.fail(scene.error(), "cannot create scene channel");
    }
    implementation.scene.emplace(std::move(scene.value()));

    implementation.events.open(outputDirectory / "events.ndjson");
    if (!implementation.events) {
        implementation.error = "cannot create events.ndjson";
        return false;
    }
    implementation.frames.open(outputDirectory / "frames.ndjson");
    if (!implementation.frames) {
        implementation.error = "cannot create frames.ndjson";
        return false;
    }
    implementation.startTime = epochNanoseconds();
    implementation.started = true;
    return true;
}

bool Telemetry::logTerrain(const Terrain& terrain) {
    auto& implementation = *implementation_;
    if (!implementation.started || !terrain.valid()) {
        implementation.error = "cannot log an invalid terrain";
        return false;
    }

    messages::TriangleListPrimitive surface;
    surface.color = messages::Color{0.16, 0.30, 0.20, 1.0};
    surface.points.reserve(terrain.geometry().triangles().size() * 3U);
    for (const auto& triangle : terrain.geometry().triangles()) {
        surface.points.push_back(point(triangle.a));
        surface.points.push_back(point(triangle.b));
        surface.points.push_back(point(triangle.c));
    }
    messages::SceneEntity entity;
    entity.frame_id = "world";
    entity.id = "terrain";
    entity.triangles.push_back(std::move(surface));
    messages::SceneUpdate update;
    update.entities.push_back(std::move(entity));
    const auto result = implementation.scene->log(
        update, implementation.logTime(0.0));
    return result == foxglove::FoxgloveError::Ok ||
        implementation.fail(result, "cannot log terrain");
}

bool Telemetry::logPath(const Path& path, double simulationTime) {
    auto& implementation = *implementation_;
    if (!implementation.started || path.empty()) {
        implementation.error = "cannot log an empty path";
        return false;
    }

    messages::LinePrimitive line;
    line.type = messages::LinePrimitive::LineType::LINE_STRIP;
    line.thickness = 0.12;
    line.color = messages::Color{0.10, 0.78, 1.0, 1.0};
    line.points.reserve(path.points.size());
    for (const auto& pathPoint : path.points) {
        line.points.push_back(point(pathPoint.position));
    }
    messages::SceneEntity entity;
    entity.frame_id = "world";
    entity.id = "planned_path";
    entity.lines.push_back(std::move(line));
    messages::SceneUpdate update;
    update.entities.push_back(std::move(entity));
    const auto result = implementation.scene->log(
        update, implementation.logTime(simulationTime));
    return result == foxglove::FoxgloveError::Ok ||
        implementation.fail(result, "cannot log path");
}

bool Telemetry::logMotionEnvelope(
    Vec3 center, Vec3 halfExtents, double simulationTime) {
    auto& implementation = *implementation_;
    if (!implementation.started || !center.finite() ||
        !halfExtents.finite() || halfExtents.x <= 0.0F ||
        halfExtents.y <= 0.0F || halfExtents.z <= 0.0F) {
        implementation.error = "cannot log an invalid motion envelope";
        return false;
    }
    messages::CubePrimitive envelope;
    envelope.pose = pose(center);
    envelope.size = messages::Vector3{
        2.0 * halfExtents.x,
        2.0 * halfExtents.y,
        2.0 * halfExtents.z};
    envelope.color = messages::Color{0.16, 0.45, 0.95, 0.14};
    messages::SceneEntity entity;
    entity.frame_id = "world";
    entity.id = "obstacle_motion_envelope";
    entity.cubes.push_back(std::move(envelope));
    messages::SceneUpdate update;
    update.entities.push_back(std::move(entity));
    const auto result = implementation.scene->log(
        update, implementation.logTime(simulationTime));
    return result == foxglove::FoxgloveError::Ok ||
        implementation.fail(result, "cannot log motion envelope");
}

bool Telemetry::logFrame(const TelemetryFrame& frame) {
    auto& implementation = *implementation_;
    if (!implementation.started || !frame.physics.finite() ||
        !frame.desiredVelocity.finite()) {
        implementation.error = "cannot log an invalid telemetry frame";
        return false;
    }

    const nlohmann::json metrics = {
        {"step", frame.step},
        {"simulation_time", frame.simulationTime},
        {"position", vectorJson(frame.physics.position)},
        {"velocity", vectorJson(frame.physics.velocity)},
        {"desired_velocity", vectorJson(frame.desiredVelocity)},
        {"goal_distance", frame.goalDistance},
        {"clearance", frame.clearance},
        {"replans", frame.replans},
        {"obstacle_contacts", frame.physics.obstacleContacts}};
    const auto encoded = metrics.dump();
    implementation.frames << encoded << '\n';
    if (!implementation.frames) {
        implementation.error = "cannot write frames.ndjson";
        return false;
    }
    auto result = implementation.metrics->log(
        reinterpret_cast<const std::byte*>(encoded.data()), encoded.size(),
        implementation.logTime(frame.simulationTime));
    if (result != foxglove::FoxgloveError::Ok) {
        return implementation.fail(result, "cannot log metrics");
    }

    messages::CubePrimitive agent;
    agent.pose = pose(frame.physics.position);
    agent.size = messages::Vector3{
        2.0 * frame.agentHalfExtents.x,
        2.0 * frame.agentHalfExtents.y,
        2.0 * frame.agentHalfExtents.z};
    agent.color = messages::Color{0.95, 0.65, 0.10, 1.0};
    messages::SceneEntity agentEntity;
    agentEntity.frame_id = "world";
    agentEntity.id = "agent";
    agentEntity.cubes.push_back(std::move(agent));

    messages::CubePrimitive obstacle;
    obstacle.pose = pose(frame.physics.obstaclePosition);
    obstacle.size = messages::Vector3{
        2.0 * frame.obstacleHalfExtents.x,
        2.0 * frame.obstacleHalfExtents.y,
        2.0 * frame.obstacleHalfExtents.z};
    obstacle.color = messages::Color{0.84, 0.18, 0.18, 0.88};
    messages::SceneEntity obstacleEntity;
    obstacleEntity.frame_id = "world";
    obstacleEntity.id = "moving_obstacle";
    obstacleEntity.cubes.push_back(std::move(obstacle));

    messages::SceneUpdate scene;
    scene.entities.push_back(std::move(agentEntity));
    scene.entities.push_back(std::move(obstacleEntity));
    result = implementation.scene->log(
        scene, implementation.logTime(frame.simulationTime));
    return result == foxglove::FoxgloveError::Ok ||
        implementation.fail(result, "cannot log dynamic scene");
}

bool Telemetry::logEvent(
    std::string type, std::string message, double simulationTime) {
    auto& implementation = *implementation_;
    if (!implementation.started || implementation.closed) {
        implementation.error = "telemetry is not open";
        return false;
    }
    implementation.events << nlohmann::json{
        {"type", std::move(type)},
        {"message", std::move(message)},
        {"simulation_time", simulationTime}}.dump() << '\n';
    if (!implementation.events) {
        implementation.error = "cannot write events.ndjson";
        return false;
    }
    return true;
}

bool Telemetry::close() {
    auto& implementation = *implementation_;
    if (!implementation.started || implementation.closed) {
        return implementation.error.empty();
    }
    implementation.events.close();
    implementation.frames.close();
    implementation.metrics->close();
    implementation.scene->close();
    if (implementation.server.has_value()) {
        const auto result = implementation.server->stop();
        if (result != foxglove::FoxgloveError::Ok) {
            return implementation.fail(result, "cannot stop Foxglove server");
        }
    }
    const auto result = implementation.writer->close();
    implementation.closed = true;
    return result == foxglove::FoxgloveError::Ok ||
        implementation.fail(result, "cannot close MCAP writer");
}

std::uint16_t Telemetry::livePort() const noexcept {
    return implementation_->server.has_value()
        ? implementation_->server->port()
        : 0U;
}

const std::string& Telemetry::error() const noexcept {
    return implementation_->error;
}

} // namespace beyond_the_stars::test_lab
