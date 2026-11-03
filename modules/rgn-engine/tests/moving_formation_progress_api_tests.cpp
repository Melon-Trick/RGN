#include <rgn/native_api.h>
#include <rgn/navigation/foundation/navigation_domain.h>

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <fstream>
#include <iostream>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
struct Case {
    std::uint32_t category, variant;
    float scale;
    std::uint64_t maximumSteps;
    std::uint32_t status, failure;
    RgnVec3 root, end, forward, up;
    std::array<RgnVec3, 2> observed, target;
    RgnVec3 velocity;
    std::size_t retained{};
};
Case readCase(const std::string& line) {
    std::istringstream input(line);
    std::vector<std::string> fields;
    std::string field;
    while (std::getline(input, field, ','))
        fields.push_back(field);
    require(fields.size() == 33, "shared progress record width");
    const auto number = [&](std::size_t at) { return std::stoul(fields[at]); };
    const auto vector = [&](std::size_t at) {
        return RgnVec3{std::stof(fields[at]), std::stof(fields[at + 1]), std::stof(fields[at + 2])};
    };
    return {static_cast<std::uint32_t>(number(0)),
            static_cast<std::uint32_t>(number(1)),
            std::stof(fields[2]),
            number(3),
            static_cast<std::uint32_t>(number(4)),
            static_cast<std::uint32_t>(number(5)),
            vector(6),
            vector(9),
            vector(12),
            vector(15),
            {vector(18), vector(21)},
            {vector(24), vector(27)},
            vector(30)};
}
bool same(RgnVec3 a, RgnVec3 b) {
    return a.x == b.x && a.y == b.y && a.z == b.z;
}
RgnNavigationStatus RGN_NATIVE_CALL stamp(void*, RgnTrajectoryConstraintStamp* output) {
    *output = {rgn::navigation_domains::volume.value(), 91, 0};
    return RGN_NAVIGATION_SUCCESS;
}
RgnNavigationStatus RGN_NATIVE_CALL contains(void* data,
                                             const RgnVec3* point,
                                             std::uint32_t* output) {
    const auto& row = *static_cast<const Case*>(data);
    *output = row.category != 3 && std::isfinite(point->x) && std::isfinite(point->y)
              && std::isfinite(point->z);
    return RGN_NAVIGATION_SUCCESS;
}
RgnNavigationStatus RGN_NATIVE_CALL
segment(void* data, const RgnVec3* from, const RgnVec3* to, float radius, std::uint32_t* output) {
    std::uint32_t a{}, b{};
    contains(data, from, &a);
    contains(data, to, &b);
    *output = a && b && std::isfinite(radius) && radius >= 0;
    return RGN_NAVIGATION_SUCCESS;
}
using Constraint =
    std::unique_ptr<RgnRetainedConstraint, decltype(&rgn_navigation_constraint_destroy)>;
using Program =
    std::unique_ptr<RgnMovingFormation, decltype(&rgn_navigation_moving_formation_destroy)>;
void RGN_NATIVE_CALL retain(void* data) {
    ++static_cast<Case*>(data)->retained;
}
void RGN_NATIVE_CALL release(void* data) {
    --static_cast<Case*>(data)->retained;
}
Constraint constraint(Case& row) {
    RgnTrajectoryConstraint callbacks = RGN_TRAJECTORY_CONSTRAINT_INIT;
    callbacks.user_data = &row;
    callbacks.stamp = stamp;
    callbacks.contains = contains;
    callbacks.permits_segment = segment;
    RgnRetainedConstraintSettings settings = RGN_RETAINED_CONSTRAINT_SETTINGS_INIT;
    settings.callbacks = &callbacks;
    settings.user_data = &row;
    settings.retain = retain;
    settings.release = release;
    RgnRetainedConstraint* value{};
    require(rgn_navigation_constraint_create(&settings, &value) == RGN_NAVIGATION_SUCCESS,
            "shared C progress oracle");
    return {value, rgn_navigation_constraint_destroy};
}
std::array<RgnMovementState, 2> observations(const Case& row) {
    std::array<RgnMovementState, 2> states{{RGN_MOVEMENT_STATE_INIT, RGN_MOVEMENT_STATE_INIT}};
    for (std::size_t i = 0; i < states.size(); ++i) {
        states[i].position = row.observed[i];
        states[i].velocity = row.velocity;
        states[i].forward = row.forward;
        states[i].up = row.up;
    }
    return states;
}
Program prepare(Case& row, const Constraint& terrain) {
    const std::uint64_t domain = rgn::navigation_domains::volume.value();
    RgnNavigationAgentProfile profile = RGN_NAVIGATION_AGENT_PROFILE_INIT;
    profile.domains = &domain;
    profile.domain_count = 1;
    profile.radius = .125F * row.scale;
    profile.height = .25F * row.scale;
    profile.maximum_speed = 2 * row.scale;
    profile.maximum_acceleration = profile.maximum_deceleration = 8 * row.scale;
    profile.maximum_jerk = 64 * row.scale;
    const auto states = observations(row);
    const std::uint64_t first = row.variant < 3 ? 1 : 2, second = 3 - first;
    const std::array<RgnMovingFormationAgent, 2> agents{
        {{first, &profile, &states[0], terrain.get(), profile.radius, profile.radius},
         {second, &profile, &states[1], terrain.get(), profile.radius, profile.radius}}};
    const std::array<RgnPluginTransform, 2> guide{
        {{row.root, row.forward, row.up}, {row.end, row.forward, row.up}}};
    RgnFormationSettings layout = RGN_FORMATION_SETTINGS_INIT;
    layout.shape = RGN_FORMATION_LINE;
    layout.spacing = row.scale;
    RgnMotionScheduleSettings schedule = RGN_MOTION_SCHEDULE_SETTINGS_INIT;
    schedule.time_step = .125F;
    schedule.maximum_steps = row.maximumSteps;
    schedule.goal_hold_seconds = .25;
    RgnMovingFormationSettings settings = RGN_MOVING_FORMATION_SETTINGS_INIT;
    settings.mode = RGN_MOVING_FORMATION_MODE_RIGID;
    settings.formation = &layout;
    settings.schedule = &schedule;
    settings.maximum_probe_distance = 4 * row.scale;
    settings.probe_resolution = .25F * row.scale;
    RgnMovingFormation* value{};
    require(
        rgn_navigation_moving_formation_build(
            &settings, agents.data(), agents.size(), guide.data(), guide.size(), nullptr, 0, &value)
                == RGN_NAVIGATION_SUCCESS
            && value,
        "C progress transport succeeds independently of path refusal");
    return {value, rgn_navigation_moving_formation_destroy};
}
std::size_t replay(const Case& row, const Program& program, const RgnMovingFormationInfo& info) {
    std::array<RgnMovingFormationTrack, 2> tracks{};
    require(rgn_navigation_moving_formation_copy_tracks(program.get(), 0, 2, tracks.data())
                    == RGN_NAVIGATION_SUCCESS
                && tracks[0].point_count == tracks[1].point_count,
            "C progress tracks share a timeline");
    std::array<std::vector<RgnTimedPoint>, 2> points;
    for (std::size_t i = 0; i < points.size(); ++i) {
        require(tracks[i].point_count >= 2, "C shared progress has timed samples");
        points[i].resize(static_cast<std::size_t>(tracks[i].point_count));
        require(rgn_navigation_moving_formation_copy_points(
                    program.get(), i, 0, points[i].size(), points[i].data())
                        == RGN_NAVIGATION_SUCCESS
                    && same(points[i].front().position, row.observed[i])
                    && same(points[i].back().position, row.target[i]),
                "C shared corpus preserves exact world endpoints");
    }
    auto states = observations(row);
    std::uint64_t point{};
    bool completed{};
    std::size_t updates{};
    for (; updates < points[0].size() && !completed; ++updates) {
        std::array<RgnMovementState, 2> next{{RGN_MOVEMENT_STATE_INIT, RGN_MOVEMENT_STATE_INIT}};
        const std::array<const RgnMovementState*, 2> inputs{&states[0], &states[1]};
        const std::array<RgnMovementState*, 2> outputs{&next[0], &next[1]};
        RgnMovingFormationStepInfo step{};
        step.struct_size = sizeof(step);
        step.struct_version = RGN_NATIVE_STRUCT_VERSION_1;
        require(rgn_navigation_moving_formation_step(program.get(),
                                                     point,
                                                     inputs.data(),
                                                     2,
                                                     nullptr,
                                                     0,
                                                     nullptr,
                                                     &step,
                                                     outputs.data(),
                                                     nullptr)
                        == RGN_NAVIGATION_SUCCESS
                    && step.status == RGN_PATH_SUCCESS && step.output_count == 2
                    && step.next_point < points[0].size(),
                "C complete retained proposal after input oracle closure");
        point = step.next_point;
        for (std::size_t i = 0; i < states.size(); ++i)
            require(same(next[i].position, points[i][point].position),
                    "C retained proposal equals its exact native forecast");
        states = next;
        completed = step.completed != 0;
    }
    require(completed && same(states[0].velocity, {}) && same(states[1].velocity, {})
                && same(states[0].acceleration, {}) && same(states[1].acceleration, {})
                && info.steps > 0,
            "C shared progress completes at rest");
    return updates;
}
bool run(Case& row) {
    auto terrain = constraint(row);
    auto program = prepare(row, terrain);
    terrain.reset(); // The native program must retain the oracle; row outlives it.
    RgnMovingFormationInfo info = RGN_MOVING_FORMATION_INFO_INIT;
    require(rgn_navigation_moving_formation_info(program.get(), &info) == RGN_NAVIGATION_SUCCESS,
            "C progress diagnostics survive input oracle closure");
    const bool matched = info.status == row.status && info.failure == row.failure;
    std::size_t updates{};
    if (matched && info.status == RGN_PATH_SUCCESS) {
        require(row.retained > 0, "C program owns callback lifetime after input closure");
        updates = replay(row, program, info);
    } else if (matched)
        require(info.track_count == 0 && info.frame_count == 0,
                "C refusal has no partial candidate");
    std::cout << "public_formation_progress category=" << row.category << " variant=" << row.variant
              << " status=" << info.status << " failure=" << info.failure << " steps=" << info.steps
              << " updates=" << updates << " matched=" << matched << '\n';
    return matched;
}
} // namespace
int main() {
    try {
        std::ifstream input(RGN_FORMATION_PROGRESS_CASES);
        require(bool(input), "shared formation progress corpus opens");
        std::string line;
        std::getline(input, line);
        std::size_t count{};
        bool matched = true;
        while (std::getline(input, line)) {
            auto row = readCase(line);
            matched = run(row) && matched;
            require(row.retained == 0, "C callback lifetime releases with the last native program");
            ++count;
        }
        require(count == 30 && matched, "all shared C progress cases match");
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
