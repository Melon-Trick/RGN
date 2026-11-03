#include <rgn/native_api.h>
#include <rgn/plugin_api.h>

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
constexpr std::uint64_t domain = RGN_NAVIGATION_DOMAIN_VOLUME;
constexpr float timeStep = 1.F / 60.F;

void require(bool condition, const char* message) {
    if (!condition)
        throw std::runtime_error(message);
}
template <class T, auto Destroy>
struct Deleter {
    void operator()(T* value) const noexcept {
        static_cast<void>(Destroy(value));
    }
};
template <class T, auto Destroy>
using Owner = std::unique_ptr<T, Deleter<T, Destroy>>;

struct Case {
    std::uint32_t category, axis;
    float scale;
    std::uint32_t algorithm;
    std::uint64_t bytes, steps;
    float lookahead, lateralVelocity, halfWidth;
    std::uint32_t admission, status;
    std::uint64_t maximumTicks;
    RgnVec3 vector(float forward, float side, float up) const {
        if (axis == 0)
            return {forward, side, up};
        if (axis == 1)
            return {up, forward, side};
        require(axis == 2, "corpus axis");
        return {side, up, forward};
    }
    float side(RgnVec3 point) const {
        return axis == 0 ? point.y : axis == 1 ? point.z : point.x;
    }
    bool permits(RgnVec3 from, RgnVec3 to, float radius) const {
        // A convex slab admits the whole swept sphere exactly when both endpoint
        // spheres fit between its planes; no samples or geometric epsilon.
        return std::isfinite(radius) && radius >= 0 && std::abs(side(from)) + radius <= halfWidth
               && std::abs(side(to)) + radius <= halfWidth;
    }
};
struct Host {
    const Case& row;
    std::size_t retained{};
};
void RGN_NATIVE_CALL retain(void* data) {
    ++static_cast<Host*>(data)->retained;
}
void RGN_NATIVE_CALL release(void* data) {
    --static_cast<Host*>(data)->retained;
}
Case readCase(const std::string& line) {
    std::istringstream input(line);
    std::vector<std::string> fields;
    for (std::string field; std::getline(input, field, ',');)
        fields.push_back(field);
    require(fields.size() == 12, "nominal-support record width");
    const auto integer = [&](std::size_t at) {
        return static_cast<std::uint32_t>(std::stoul(fields[at]));
    };
    return {integer(0),
            integer(1),
            std::stof(fields[2]),
            integer(3),
            std::stoull(fields[4]),
            std::stoull(fields[5]),
            std::stof(fields[6]),
            std::stof(fields[7]),
            std::stof(fields[8]),
            integer(9),
            integer(10),
            std::stoull(fields[11])};
}
RgnNavigationStatus RGN_NATIVE_CALL stamp(void*, RgnTrajectoryConstraintStamp* out) {
    *out = {domain, 91, 1};
    return RGN_NAVIGATION_SUCCESS;
}
RgnNavigationStatus RGN_NATIVE_CALL contains(void* data, const RgnVec3* point, std::uint32_t* out) {
    const auto& row = static_cast<const Host*>(data)->row;
    *out = std::isfinite(point->x) && std::isfinite(point->y) && std::isfinite(point->z)
           && std::abs(row.side(*point)) <= row.halfWidth;
    return RGN_NAVIGATION_SUCCESS;
}
RgnNavigationStatus RGN_NATIVE_CALL
segment(void* data, const RgnVec3* from, const RgnVec3* to, float radius, std::uint32_t* out) {
    *out = static_cast<const Host*>(data)->row.permits(*from, *to, radius);
    return RGN_NAVIGATION_SUCCESS;
}
RgnNavigationStatus RGN_NATIVE_CALL captureConstraint(void* data,
                                                      const RgnNavigationPath*,
                                                      RgnRetainedConstraint** out) {
    RgnTrajectoryConstraint callbacks = RGN_TRAJECTORY_CONSTRAINT_INIT;
    callbacks.user_data = data;
    callbacks.stamp = stamp;
    callbacks.contains = contains;
    callbacks.permits_segment = segment;
    RgnRetainedConstraintSettings settings = RGN_RETAINED_CONSTRAINT_SETTINGS_INIT;
    settings.callbacks = &callbacks;
    // The host outlives every handle; the counters verify native callback retention.
    settings.user_data = data;
    settings.retain = retain;
    settings.release = release;
    return rgn_navigation_constraint_create(&settings, out);
}
RgnPluginStatus RGN_PLUGIN_CALL revision(void*, std::uint64_t* out) {
    *out = 1;
    return RGN_PLUGIN_SUCCESS;
}
RgnPluginPathStatus RGN_PLUGIN_CALL route(void* data, const RgnPluginPathRequest* request) {
    const auto& row = static_cast<const Host*>(data)->row;
    RgnPathPoint point{};
    point.direction = point.facing_direction = row.vector(1, 0, 0);
    point.clearance = row.halfWidth;
    point.recommended_speed = 2 * row.scale;
    for (const auto position : {request->start, request->goal}) {
        point.position = position;
        if (request->writer.append(request->writer.context, &point) != RGN_PLUGIN_SUCCESS)
            return RGN_PLUGIN_PATH_INVALID_REQUEST;
    }
    const RgnPluginPathSummary summary{3 * row.scale, 0, 0, row.halfWidth};
    request->writer.set_summary(request->writer.context, &summary);
    return RGN_PLUGIN_PATH_SUCCESS;
}
RgnNavigationAgentProfile profile(const Case& row) {
    RgnNavigationAgentProfile out = RGN_NAVIGATION_AGENT_PROFILE_INIT;
    out.domains = &domain;
    out.domain_count = 1;
    out.radius = .2F * row.scale;
    out.height = .4F * row.scale;
    out.maximum_speed = 2 * row.scale;
    out.maximum_acceleration = out.maximum_deceleration = 8 * row.scale;
    out.maximum_jerk = 64 * row.scale;
    out.maximum_turn_rate_radians = 3;
    return out;
}
RgnMovementControllerSettings movement(const Case& row) {
    RgnMovementControllerSettings out = RGN_MOVEMENT_CONTROLLER_SETTINGS_INIT;
    out.waypoint_tolerance *= row.scale;
    out.look_ahead_distance = row.lookahead;
    out.slowdown_distance *= row.scale;
    out.minimum_progress_distance *= row.scale;
    out.arrival_tolerance *= row.scale;
    return out;
}
void installPlan(Host& host, RgnMovementController* controller) {
    const auto& row = host.row;
    RgnPluginProviderDescriptor descriptor = RGN_PLUGIN_PROVIDER_DESCRIPTOR_INIT;
    descriptor.name = {"nominal-support", 15};
    descriptor.domain = domain;
    descriptor.bounds = {{-10 * row.scale, -10 * row.scale, -10 * row.scale},
                         {10 * row.scale, 10 * row.scale, 10 * row.scale}};
    descriptor.user_data = &host;
    descriptor.plan = route;
    descriptor.checked_revision = revision;
    RgnNavigationProviderSettings settings = RGN_NAVIGATION_PROVIDER_SETTINGS_INIT;
    settings.descriptor = &descriptor;
    settings.user_data = &host;
    settings.retain = retain;
    settings.release = release;
    settings.capture_constraint = captureConstraint;
    RgnNavigationProvider* providerRaw{};
    require(rgn_navigation_provider_create(&settings, &providerRaw) == RGN_NAVIGATION_SUCCESS,
            "public host provider");
    Owner<RgnNavigationProvider, rgn_navigation_provider_destroy> provider(providerRaw);
    RgnNavigationEngineCreateInfo create = RGN_NAVIGATION_ENGINE_CREATE_INFO_INIT;
    RgnNavigationEngine* engineRaw{};
    require(rgn_navigation_engine_create(&create, &engineRaw) == RGN_NAVIGATION_SUCCESS,
            "public Engine");
    Owner<RgnNavigationEngine, rgn_navigation_engine_destroy> engine(engineRaw);
    RgnNavigationEngineRegionInfo region = RGN_NAVIGATION_ENGINE_REGION_INFO_INIT;
    require(rgn_navigation_engine_add_provider(engine.get(), provider.get(), &region)
                == RGN_NAVIGATION_SUCCESS,
            "public provider registration");
    RgnNavigationEngineHandle agent{};
    const auto body = profile(row);
    const auto follow = movement(row);
    require(rgn_navigation_engine_agent_create(engine.get(), &body, &follow, &agent)
                == RGN_NAVIGATION_SUCCESS,
            "public Engine agent");
    const RgnVec3 start{}, goal = row.vector(3 * row.scale, 0, 0);
    RgnNavigationEngineStartInfo started = RGN_NAVIGATION_ENGINE_START_INFO_INIT;
    require(rgn_navigation_engine_navigate(engine.get(), &agent, &start, &goal, &started)
                == RGN_NAVIGATION_SUCCESS,
            "public provider route");
    RgnMotionPlan* planRaw{};
    require(rgn_navigation_engine_get_motion_plan(engine.get(), &agent, &planRaw)
                == RGN_NAVIGATION_SUCCESS,
            "public retained motion plan");
    Owner<RgnMotionPlan, rgn_motion_plan_destroy> plan(planRaw);
    require(rgn_movement_controller_set_motion_plan(controller, plan.get())
                == RGN_NAVIGATION_SUCCESS,
            "controller retains the public plan after provider/world owners close");
}
bool same(RgnVec3 a, RgnVec3 b) {
    return a.x == b.x && a.y == b.y && a.z == b.z;
}
bool same(const RgnMovementState& a, const RgnMovementState& b) {
    return same(a.position, b.position) && same(a.velocity, b.velocity)
           && same(a.acceleration, b.acceleration) && same(a.forward, b.forward) && same(a.up, b.up)
           && a.support == b.support;
}
void runCase(const Case& row) {
    Host host{row};
    const auto body = profile(row);
    const auto follow = movement(row);
    RgnMovementController* controllerRaw{};
    require(rgn_movement_controller_create(&body, &follow, &controllerRaw)
                == RGN_NAVIGATION_SUCCESS,
            "public controller");
    Owner<RgnMovementController, rgn_movement_controller_destroy> controller(controllerRaw);
    installPlan(host, controller.get());
    require(host.retained > 0, "constraint outlives closed provider/world handles");
    RgnOrcaSettings settings = RGN_ORCA_SETTINGS_INIT;
    settings.time_step = timeStep;
    RgnAvoidanceSystem* systemRaw{};
    require(rgn_orca_create(&settings, &systemRaw) == RGN_NAVIGATION_SUCCESS, "public ORCA");
    Owner<RgnAvoidanceSystem, rgn_avoidance_destroy> system(systemRaw);
    RgnOrcaAgentSettings agentSettings = RGN_ORCA_AGENT_SETTINGS_INIT;
    agentSettings.maximum_speed = body.maximum_speed;
    agentSettings.shape.radius = body.radius;
    RgnMovementState observed = RGN_MOVEMENT_STATE_INIT;
    observed.velocity = row.vector(row.scale, row.lateralVelocity, 0);
    observed.forward = row.vector(1, 0, 0);
    observed.up = row.vector(0, 0, 1);
    std::uint64_t agent{};
    require(rgn_orca_add_agent(system.get(), &observed.position, &agentSettings, &agent)
                == RGN_NAVIGATION_SUCCESS,
            "public physical actor");
    RgnAvoidanceMotionSettings motion = RGN_AVOIDANCE_MOTION_SETTINGS_INIT;
    require(rgn_avoidance_observe_motion(system.get(), agent, &body, &observed, &motion)
                == RGN_NAVIGATION_SUCCESS,
            "public complete observation");
    RgnCancellationToken* cancellationRaw{};
    require(rgn_navigation_cancellation_create(&cancellationRaw) == RGN_NAVIGATION_SUCCESS,
            "public cancellation");
    Owner<RgnCancellationToken, rgn_navigation_cancellation_destroy> cancellation(cancellationRaw);
    if (row.category == 4)
        require(rgn_navigation_cancellation_cancel(cancellation.get()) == RGN_NAVIGATION_SUCCESS,
                "cancel before admission");
    RgnExecutionControl execution = RGN_EXECUTION_CONTROL_INIT;
    execution.cancellation = cancellation.get();
    RgnAvoidanceIntentSettings limits = RGN_AVOIDANCE_INTENT_SETTINGS_INIT;
    limits.execution = &execution;
    limits.forecast_algorithm = row.algorithm;
    limits.maximum_bytes = row.bytes;
    limits.maximum_forecast_steps = row.steps;
    RgnAvoidanceMotionIntent intent = RGN_AVOIDANCE_MOTION_INTENT_INIT;
    intent.agent = agent;
    intent.controller = controller.get();
    intent.revision = 1;
    bool arrived{};
    const auto maximumTicks = row.category < 2 ? row.maximumTicks : 1;
    for (std::uint64_t tick = 0; tick < maximumTicks; ++tick) {
        RgnMovementCommand command = RGN_MOVEMENT_COMMAND_INIT;
        require(rgn_movement_controller_update(controller.get(), &observed, timeStep, &command)
                        == RGN_NAVIGATION_SUCCESS
                    && command.valid,
                "current nominal step is executable");
        require(rgn_avoidance_set_preferred_velocity(system.get(), agent, &command.desired_velocity)
                    == RGN_NAVIGATION_SUCCESS,
                "unchanged public preferred velocity");
        RgnAvoidanceIntentInfo result = RGN_AVOIDANCE_INTENT_INFO_INIT;
        require(rgn_avoidance_step_intents(system.get(), &intent, 1, &limits, &result)
                    == RGN_NAVIGATION_SUCCESS,
                "public intent transaction");
        if (tick == 0) {
            if (result.admission != row.admission || result.status != row.status)
                std::cerr << "c_nominal_mismatch=" << row.category << ',' << row.axis << ','
                          << row.scale << ',' << row.algorithm << ',' << result.admission << ','
                          << result.status << '\n';
            require(result.admission == row.admission && result.status == row.status,
                    "shared public nominal-support outcome");
        } else
            require(result.admission != RGN_AVOIDANCE_ADMISSION_NONE
                        && (result.status == RGN_AVOIDANCE_INTENT_SUCCESS
                            || result.status == RGN_AVOIDANCE_INTENT_NOT_REQUESTED),
                    "positive journey has no hidden forecast refusal or retry");
        require(result.forecast_steps <= row.steps && result.retained_bytes <= row.bytes,
                "public work and memory bounds");
        RgnMovementState after = RGN_MOVEMENT_STATE_INIT;
        require(rgn_avoidance_motion_state(system.get(), agent, &after) == RGN_NAVIGATION_SUCCESS,
                "public state after admission");
        require(result.admission == RGN_AVOIDANCE_ADMISSION_NONE
                    ? same(observed, after)
                    : row.permits(observed.position, after.position, body.radius),
                "refusal preserves complete state; publication preserves retained support");
        std::cout << "c_nominal_support=" << row.category << ',' << row.axis << ',' << row.scale
                  << ',' << row.algorithm << ',' << tick << ',' << result.admission << ','
                  << result.status << ',' << result.forecast_steps << ',' << result.retained_bytes;
        const auto vector = [](RgnVec3 value) {
            std::cout << ',' << value.x << ',' << value.y << ',' << value.z;
        };
        vector(after.position);
        vector(after.velocity);
        vector(after.acceleration);
        vector(after.forward);
        vector(after.up);
        std::cout << ',' << after.support << '\n';
        observed = after;
        if (command.reached_path_end && same(after.velocity, {}) && same(after.acceleration, {})) {
            arrived = true;
            break;
        }
    }
    require(row.category >= 2 || arrived, "public journey reaches observed terminal rest");
    system.reset();
    controller.reset();
    require(host.retained == 0, "all native callback owners are released");
}
} // namespace
int main(int argc, char** argv) {
    try {
        std::cout << std::setprecision(std::numeric_limits<float>::max_digits10);
        require(argc == 2, "shared nominal-support corpus path");
        std::ifstream input(argv[1]);
        std::string line;
        require(input.good() && static_cast<bool>(std::getline(input, line)),
                "shared corpus header");
        std::size_t cases{};
        while (std::getline(input, line))
            if (!line.empty()) {
                runCase(readCase(line));
                ++cases;
            }
        require(cases == 90, "five categories, three axes/scales, both forecast strategies");
        std::cout << "c_nominal_support_cases=" << cases << '\n';
    } catch (const std::exception& failure) {
        std::cerr << failure.what() << '\n';
        return 1;
    }
}
