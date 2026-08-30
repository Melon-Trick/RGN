#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/tools/rerun_telemetry.h>

#include <cstdint>
#include <cstdlib> // IWYU pragma: keep
#include <filesystem>
#include <memory>
#include <processenv.h>
#include <span>

#include "rerun/archetypes/scalars.hpp"
#include "rerun/archetypes/text_log.hpp"
#include "rerun/archetypes/view_coordinates.hpp"
#include "rerun/error.hpp"
#include "rerun/log_sink.hpp"
#include "rerun/recording_stream.hpp"
#include "rerun/spawn_options.hpp"
#if defined(_WIN32)
    #ifndef WIN32_LEAN_AND_MEAN
        #define WIN32_LEAN_AND_MEAN
    #endif
#endif
#if defined(__GNUC__) || defined(__clang__)
    #pragma GCC diagnostic push
    #pragma GCC diagnostic ignored "-Wdouble-promotion"
#endif
#include <rerun.hpp>
#if defined(__GNUC__) || defined(__clang__)
    #pragma GCC diagnostic pop
#endif
#include <string>
#include <utility>
#include <vector>

namespace beyond_the_stars::tools {
namespace {

[[nodiscard]] bool hasEnvironmentVariable(const char* name) noexcept {
#if defined(_WIN32)
    return GetEnvironmentVariableA(name, nullptr, 0) != 0;
#else
    return std::getenv(name) != nullptr;
#endif
}

[[nodiscard]] rerun::Position3D position(Vec3 value) noexcept {
    return {value.x, value.y, value.z};
}

[[nodiscard]] rerun::Vector3D vector(Vec3 value) noexcept {
    return {value.x, value.y, value.z};
}

[[nodiscard]] rerun::Color color(RerunColor value) noexcept {
    return {value.red, value.green, value.blue, value.alpha};
}

} // namespace

struct RerunTelemetry::Implementation {
    std::unique_ptr<rerun::RecordingStream> recording;
    std::string error;
    bool started{};
    bool closed{};

    [[nodiscard]] bool accept(const rerun::Error& result, std::string action) {
        if (result.is_ok())
            return true;
        error = std::move(action) + ": " + result.description;
        return false;
    }

    void setTime(double simulationTime, std::size_t step = 0U) const {
        recording->set_time_duration_secs("simulation_time", simulationTime);
        recording->set_time_sequence("simulation_step", static_cast<std::int64_t>(step));
    }
};

RerunTelemetry::RerunTelemetry() : implementation_(std::make_unique<Implementation>()) {}

RerunTelemetry::~RerunTelemetry() = default;
RerunTelemetry::RerunTelemetry(RerunTelemetry&&) noexcept = default;
RerunTelemetry& RerunTelemetry::operator=(RerunTelemetry&&) noexcept = default;

bool RerunTelemetry::start(const std::filesystem::path& outputDirectory,
                           bool live,
                           bool spawnViewer,
                           const std::string& recordingId) {
    auto& implementation = *implementation_;
    implementation.recording = std::make_unique<rerun::RecordingStream>(
        "beyond-the-stars-navigation-laboratory", recordingId);
    const std::string recordingPath = (outputDirectory / "telemetry.rrd").string();

    if (live) {
        rerun::SpawnOptions options;
        const std::filesystem::path nativeViewer{BTS_RERUN_NATIVE_EXECUTABLE};
        const std::filesystem::path windowsViewer{BTS_RERUN_WINDOWS_EXECUTABLE};
        const bool runningUnderWsl =
            hasEnvironmentVariable("WSL_INTEROP") || hasEnvironmentVariable("WSL_DISTRO_NAME");
        const bool useWindowsViewer =
            runningUnderWsl && std::filesystem::is_regular_file(windowsViewer);
        const bool useNativeViewer =
            !useWindowsViewer && std::filesystem::is_regular_file(nativeViewer);
        const char* viewerExecutable = useWindowsViewer  ? BTS_RERUN_WINDOWS_EXECUTABLE
                                       : useNativeViewer ? BTS_RERUN_NATIVE_EXECUTABLE
                                                         : nullptr;
        if (viewerExecutable)
            options.executable_path = viewerExecutable;
        options.hide_welcome_screen = true;
        options.detach_process = true;
        if (spawnViewer) {
            if (!implementation.accept(implementation.recording->spawn(options),
                                       "cannot start the Rerun viewer")) {
                return false;
            }
        }
        if (!implementation.accept(implementation.recording->set_sinks(
                                       rerun::FileSink{recordingPath}, rerun::GrpcSink{}),
                                   "cannot configure live Rerun sinks")) {
            return false;
        }
    } else if (!implementation.accept(
                   implementation.recording->set_sinks(rerun::FileSink{recordingPath}),
                   "cannot create the Rerun recording")) {
        return false;
    }

    if (!implementation.accept(implementation.recording->try_log_static(
                                   "world", rerun::ViewCoordinates::RIGHT_HAND_Z_UP),
                               "cannot configure the Rerun coordinate system")) {
        return false;
    }
    implementation.started = true;
    return true;
}

bool RerunTelemetry::logTerrain(std::span<const Vec3> vertices,
                                std::span<const RerunColor> colors) {
    auto& implementation = *implementation_;
    if (!implementation.started || vertices.empty() || vertices.size() != colors.size()) {
        implementation.error = "cannot log invalid Rerun terrain data";
        return false;
    }
    std::vector<rerun::Position3D> positions;
    std::vector<rerun::Color> vertexColors;
    positions.reserve(vertices.size());
    vertexColors.reserve(colors.size());
    for (const Vec3 vertex : vertices)
        positions.push_back(position(vertex));
    for (const RerunColor vertexColor : colors)
        vertexColors.push_back(color(vertexColor));
    return implementation.accept(
        implementation.recording->try_log_static(
            "world/terrain", rerun::Mesh3D(positions).with_vertex_colors(vertexColors)),
        "cannot log terrain to Rerun");
}

bool RerunTelemetry::logPath(std::span<const Vec3> points, double simulationTime) {
    auto& implementation = *implementation_;
    if (!implementation.started || points.size() < 2U) {
        implementation.error = "cannot log an invalid Rerun path";
        return false;
    }
    implementation.setTime(simulationTime);
    std::vector<rerun::Position3D> positions;
    positions.reserve(points.size());
    for (const Vec3 pointValue : points)
        positions.push_back(position(pointValue));
    const std::vector<rerun::LineStrip3D> strips{rerun::LineStrip3D{positions}};
    if (!implementation.accept(
            implementation.recording->try_log("world/navigation/path",
                                              rerun::LineStrips3D(strips)
                                                  .with_colors(rerun::Color{85, 135, 170})
                                                  .with_radii(rerun::Radius::ui_points(2.0F))),
            "cannot log path to Rerun")) {
        return false;
    }
    return implementation.accept(
        implementation.recording->try_log(
            "world/navigation/endpoints",
            rerun::Ellipsoids3D::from_centers_and_radii({positions.front(), positions.back()},
                                                        {0.4F, 0.6F})
                .with_colors({rerun::Color{235, 235, 235}, rerun::Color{35, 255, 70}})),
        "cannot log path endpoints to Rerun");
}

bool RerunTelemetry::logTrajectory(std::span<const Vec3> points, double simulationTime) {
    auto& implementation = *implementation_;
    if (!implementation.started || points.size() < 2U) {
        implementation.error = "cannot log an invalid Rerun trajectory";
        return false;
    }
    implementation.setTime(simulationTime);
    std::vector<rerun::Position3D> positions;
    positions.reserve(points.size());
    for (const Vec3 pointValue : points)
        positions.push_back(position(pointValue));
    return implementation.accept(
        implementation.recording->try_log("world/navigation/smoothed_trajectory",
                                          rerun::LineStrips3D({rerun::LineStrip3D{positions}})
                                              .with_colors(rerun::Color{255, 205, 45})
                                              .with_radii(rerun::Radius::ui_points(5.0F))),
        "cannot log trajectory to Rerun");
}

bool RerunTelemetry::logMotionEnvelope(Vec3 center, Vec3 halfExtents, double simulationTime) {
    auto& implementation = *implementation_;
    if (!implementation.started || !center.finite() || !halfExtents.finite()) {
        implementation.error = "cannot log an invalid Rerun motion envelope";
        return false;
    }
    implementation.setTime(simulationTime);
    return implementation.accept(
        implementation.recording->try_log(
            "world/navigation/motion_envelope",
            rerun::Boxes3D::from_centers_and_half_sizes({position(center)}, {vector(halfExtents)})
                .with_colors(rerun::Color{40, 115, 240, 55})),
        "cannot log motion envelope to Rerun");
}

bool RerunTelemetry::logFrame(const RerunFrame& frame) {
    auto& implementation = *implementation_;
    if (!implementation.started || !frame.agentPosition.finite() || !frame.obstaclePosition.finite()
        || !frame.velocity.finite() || !frame.desiredVelocity.finite()) {
        implementation.error = "cannot log an invalid Rerun frame";
        return false;
    }
    implementation.setTime(frame.simulationTime, frame.step);
    const auto& recording = *implementation.recording;
    if (!implementation.accept(
            recording.try_log("world/agent/body",
                              rerun::Ellipsoids3D::from_centers_and_half_sizes(
                                  {position(frame.agentPosition)}, {vector(frame.agentHalfExtents)})
                                  .with_colors(rerun::Color{245, 165, 25})),
            "cannot log agent to Rerun")
        || !implementation.accept(
            recording.try_log(
                "world/obstacle/body",
                rerun::Boxes3D::from_centers_and_half_sizes({position(frame.obstaclePosition)},
                                                            {vector(frame.obstacleHalfExtents)})
                    .with_colors(rerun::Color{215, 45, 45, 225})),
            "cannot log obstacle to Rerun")
        || !implementation.accept(
            recording.try_log("world/agent/desired_velocity",
                              rerun::Arrows3D::from_vectors({vector(frame.desiredVelocity)})
                                  .with_origins({position(frame.agentPosition)})
                                  .with_colors(rerun::Color{90, 220, 255})),
            "cannot log desired velocity to Rerun")) {
        return false;
    }
    recording.log("metrics/goal_distance", rerun::Scalars(frame.goalDistance));
    recording.log("metrics/clearance", rerun::Scalars(frame.clearance));
    recording.log("metrics/obstacle_separation", rerun::Scalars(frame.obstacleSeparation));
    recording.log("metrics/replans", rerun::Scalars(static_cast<double>(frame.replans)));
    recording.log("metrics/speed", rerun::Scalars(frame.velocity.length()));
    return true;
}

bool RerunTelemetry::logEvent(const std::string& type,
                              const std::string& message,
                              double simulationTime) {
    auto& implementation = *implementation_;
    if (!implementation.started) {
        implementation.error = "Rerun telemetry is not open";
        return false;
    }
    implementation.setTime(simulationTime);
    return implementation.accept(
        implementation.recording->try_log("events", rerun::TextLog(type + ": " + message)),
        "cannot log event to Rerun");
}

bool RerunTelemetry::flush() {
    auto& implementation = *implementation_;
    if (!implementation.started || implementation.closed) {
        implementation.error = "Rerun telemetry is not open";
        return false;
    }
    return implementation.accept(implementation.recording->flush_blocking(10.0F),
                                 "cannot flush Rerun telemetry");
}

bool RerunTelemetry::close() {
    auto& implementation = *implementation_;
    if (!implementation.started || implementation.closed)
        return implementation.error.empty();
    implementation.closed = true;
    return implementation.accept(implementation.recording->flush_blocking(10.0F),
                                 "cannot flush Rerun telemetry");
}

const std::string& RerunTelemetry::error() const noexcept {
    return implementation_->error;
}

} // namespace beyond_the_stars::tools
