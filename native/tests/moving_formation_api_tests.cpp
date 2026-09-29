#include <beyond_the_stars/native_api.h>
#include <beyond_the_stars/navigation/foundation/navigation_domain.h>

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <vector>

namespace {
void require(bool condition, const char* why) {
    if (!condition)
        throw std::runtime_error(why);
}
BtsNavigationStatus BTS_NATIVE_CALL stamp(void*, BtsTrajectoryConstraintStamp* output) {
    *output = {beyond_the_stars::navigation_domains::volume.value(), 91, 0};
    return BTS_NAVIGATION_SUCCESS;
}
BtsNavigationStatus BTS_NATIVE_CALL contains(void*, const BtsVec3* point, uint32_t* output) {
    *output = std::isfinite(point->x) && std::isfinite(point->y) && std::isfinite(point->z)
              && std::abs(point->y) <= 5 && std::abs(point->z) <= 5;
    return BTS_NAVIGATION_SUCCESS;
}
BtsNavigationStatus BTS_NATIVE_CALL
segment(void*, const BtsVec3* from, const BtsVec3* to, float radius, uint32_t* output) {
    uint32_t a{}, b{};
    contains(nullptr, from, &a);
    contains(nullptr, to, &b);
    *output = a && b && radius >= 0 && std::abs(from->y) + radius <= 5
              && std::abs(to->y) + radius <= 5 && std::abs(from->z) + radius <= 5
              && std::abs(to->z) + radius <= 5;
    return BTS_NAVIGATION_SUCCESS;
}
void contracts() {
    BtsTrajectoryConstraint callbacks = BTS_TRAJECTORY_CONSTRAINT_INIT;
    callbacks.stamp = stamp;
    callbacks.contains = contains;
    callbacks.permits_segment = segment;
    BtsRetainedConstraintSettings retained = BTS_RETAINED_CONSTRAINT_SETTINGS_INIT;
    retained.callbacks = &callbacks;
    BtsRetainedConstraint* terrain{};
    require(bts_navigation_constraint_create(&retained, &terrain) == BTS_NAVIGATION_SUCCESS,
            "moving formation retains existing oracle contract");
    BtsNavigationAgentProfile profile = BTS_NAVIGATION_AGENT_PROFILE_INIT;
    const uint64_t domain = beyond_the_stars::navigation_domains::volume.value();
    profile.domains = &domain;
    profile.domain_count = 1;
    profile.radius = .2F;
    profile.maximum_speed = 1.5F;
    profile.maximum_acceleration = profile.maximum_deceleration = 4;
    profile.maximum_jerk = 40;
    std::array<BtsMovementState, 2> observed{{BTS_MOVEMENT_STATE_INIT, BTS_MOVEMENT_STATE_INIT}};
    observed[0].position = {0, -1, 0};
    observed[1].position = {0, 1, 0};
    const std::array<BtsMovingFormationAgent, 2> agents{
        {{1, &profile, &observed[0], terrain, .2F, .2F},
         {2, &profile, &observed[1], terrain, .2F, .2F}}};
    const std::array<BtsPluginTransform, 3> guide{{{{0, 0, 0}, {1, 0, 0}, {0, 0, 1}},
                                                   {{3, 0, 0}, {1, 0, 0}, {0, 0, 1}},
                                                   {{6, 0, 0}, {1, 0, 0}, {0, 0, 1}}}};
    BtsFormationSettings layout = BTS_FORMATION_SETTINGS_INIT;
    layout.shape = BTS_FORMATION_LINE;
    layout.spacing = 2;
    BtsMotionScheduleSettings timing = BTS_MOTION_SCHEDULE_SETTINGS_INIT;
    timing.time_step = 1.F / 30.F;
    BtsMovingFormationSettings settings = BTS_MOVING_FORMATION_SETTINGS_INIT;
    settings.formation = &layout;
    settings.schedule = &timing;
    BtsMovingFormation* result{};
    require(bts_navigation_moving_formation_build(&settings,
                                                  agents.data(),
                                                  agents.size(),
                                                  guide.data(),
                                                  guide.size(),
                                                  nullptr,
                                                  0,
                                                  &result)
                    == BTS_NAVIGATION_SUCCESS
                && result,
            "C physical formation preparation");
    BtsMovingFormationInfo info = BTS_MOVING_FORMATION_INFO_INIT;
    require(bts_navigation_moving_formation_info(result, &info) == BTS_NAVIGATION_SUCCESS
                && info.status == BTS_PATH_SUCCESS
                && info.failure == BTS_MOVING_FORMATION_FAILURE_NONE && info.legs == 1
                && info.track_count == 2 && info.frame_count == 3 && !info.restoration_attempted
                && info.restoration_status == BTS_PATH_SUCCESS
                && info.restoration_failure == BTS_MOVING_FORMATION_FAILURE_NONE && !info.reserved,
            "C physical diagnostics preserve collinear continuity");
    auto legacy = info;
    legacy.struct_size = 104;
    legacy.restoration_attempted = legacy.restoration_status = legacy.restoration_failure =
        legacy.reserved = 0x12345678;
    require(bts_navigation_moving_formation_info(result, &legacy) == BTS_NAVIGATION_SUCCESS
                && legacy.struct_size == 104 && legacy.track_count == 2
                && legacy.restoration_attempted == 0x12345678
                && legacy.restoration_status == 0x12345678
                && legacy.restoration_failure == 0x12345678 && legacy.reserved == 0x12345678,
            "legacy formation info preserves its entire unavailable tail");
    for (std::uint32_t size = 105; size < sizeof(BtsMovingFormationInfo); ++size) {
        legacy.struct_size = size;
        legacy.status = 777;
        require(bts_navigation_moving_formation_info(result, &legacy)
                        == BTS_NAVIGATION_INVALID_ARGUMENT
                    && legacy.status == 777 && legacy.reserved == 0x12345678,
                "partial restoration tails are refused before any write");
    }
    std::array<BtsMovingFormationTrack, 2> tracks{};
    require(bts_navigation_moving_formation_copy_tracks(result, 0, tracks.size(), tracks.data())
                    == BTS_NAVIGATION_SUCCESS
                && tracks[0].point_count == tracks[1].point_count,
            "C synchronized track counts");
    std::vector<BtsTimedPoint> points(static_cast<std::size_t>(tracks[0].point_count));
    require(bts_navigation_moving_formation_copy_points(result, 0, 0, points.size(), points.data())
                    == BTS_NAVIGATION_SUCCESS
                && points.front().position.x == 0 && points.back().position.x == 6,
            "C physical trajectory endpoints");
    tracks[0].agent = 777;
    require(bts_navigation_moving_formation_copy_tracks(result, 1, tracks.size(), tracks.data())
                    == BTS_NAVIGATION_INVALID_ARGUMENT
                && tracks[0].agent == 777,
            "invalid C ranges preserve output");
    --info.struct_size;
    info.status = 777;
    require(bts_navigation_moving_formation_info(result, &info) == BTS_NAVIGATION_INVALID_ARGUMENT
                && info.status == 777,
            "truncated C output prefixes preserve memory");
    info.struct_size = sizeof(info);
    bts_navigation_moving_formation_destroy(result);
    --settings.struct_size;
    require(bts_navigation_moving_formation_build(&settings,
                                                  agents.data(),
                                                  agents.size(),
                                                  guide.data(),
                                                  guide.size(),
                                                  nullptr,
                                                  0,
                                                  &result)
                    == BTS_NAVIGATION_INVALID_ARGUMENT
                && !result,
            "truncated C settings refused before field access");
    settings.struct_size = sizeof(settings);
    require(bts_navigation_moving_formation_build(&settings,
                                                  agents.data(),
                                                  std::numeric_limits<uint64_t>::max(),
                                                  guide.data(),
                                                  guide.size(),
                                                  nullptr,
                                                  0,
                                                  &result)
                    == BTS_NAVIGATION_INVALID_ARGUMENT
                && !result,
            "overflowing array allocation refused before copying input");
    settings.mode = 99;
    require(bts_navigation_moving_formation_build(&settings,
                                                  agents.data(),
                                                  agents.size(),
                                                  guide.data(),
                                                  guide.size(),
                                                  nullptr,
                                                  0,
                                                  &result)
                    == BTS_NAVIGATION_INVALID_ARGUMENT
                && !result,
            "unknown C mode refused before execution");
    settings.mode = BTS_MOVING_FORMATION_MODE_RIGID;
    profile.move_only_in_facing_direction = 1;
    require(bts_navigation_moving_formation_build(&settings,
                                                  agents.data(),
                                                  agents.size(),
                                                  guide.data(),
                                                  guide.size(),
                                                  nullptr,
                                                  0,
                                                  &result)
                    == BTS_NAVIGATION_SUCCESS
                && bts_navigation_moving_formation_info(result, &info) == BTS_NAVIGATION_SUCCESS
                && info.failure == BTS_MOVING_FORMATION_FAILURE_UNSUPPORTED_CAPABILITY
                && info.track_count == 0,
            "C unsupported capability is explicit, never a partial schedule");
    bts_navigation_moving_formation_destroy(result);
    profile.move_only_in_facing_direction = 0;
    BtsRetainedBudget* programBudget{};
    require(bts_navigation_retained_budget_create(64ULL * 1024 * 1024, &programBudget)
                == BTS_NAVIGATION_SUCCESS,
            "program allocation ledger A");
    BtsExecutionControl preparation{
        sizeof(preparation), BTS_NATIVE_STRUCT_VERSION_1, programBudget, nullptr, 0};
    settings.execution = &preparation;
    require(bts_navigation_moving_formation_build(&settings,
                                                  agents.data(),
                                                  agents.size(),
                                                  guide.data(),
                                                  guide.size(),
                                                  nullptr,
                                                  0,
                                                  &result)
                == BTS_NAVIGATION_SUCCESS,
            "independent result capture");
    bts_navigation_constraint_destroy(terrain);
    require(bts_navigation_moving_formation_info(result, &info) == BTS_NAVIGATION_SUCCESS
                && info.status == BTS_PATH_SUCCESS
                && bts_navigation_moving_formation_copy_points(
                       result, 0, 0, points.size(), points.data())
                       == BTS_NAVIGATION_SUCCESS
                && points.back().position.x == 6,
            "copied physical result survives input support destruction");
    // Retained transport now executes the same native program after input terrain closure.
    std::array<BtsMovementState, 2> next{{BTS_MOVEMENT_STATE_INIT, BTS_MOVEMENT_STATE_INIT}};
    std::array<BtsMovementCommand, 2> commands{
        {BTS_MOVEMENT_COMMAND_INIT, BTS_MOVEMENT_COMMAND_INIT}};
    const std::array<const BtsMovementState*, 2> inputPointers{&observed[0], &observed[1]};
    const std::array<BtsMovementState*, 2> outputPointers{&next[0], &next[1]};
    const std::array<BtsMovementCommand*, 2> commandPointers{&commands[0], &commands[1]};
    BtsMovingFormationStepInfo step{};
    step.struct_size = sizeof(step);
    step.struct_version = BTS_NATIVE_STRUCT_VERSION_1;
    next[0].position.x = 777;
    --next[1].struct_size;
    require(bts_navigation_moving_formation_step(result,
                                                 0,
                                                 inputPointers.data(),
                                                 2,
                                                 nullptr,
                                                 0,
                                                 nullptr,
                                                 &step,
                                                 outputPointers.data(),
                                                 commandPointers.data())
                    == BTS_NAVIGATION_INVALID_ARGUMENT
                && next[0].position.x == 777,
            "invalid second output refuses before touching first");
    ++next[1].struct_size;
    const auto originalY = observed[1].position.y;
    observed[1].position.y += .1F;
    require(bts_navigation_moving_formation_step(result,
                                                 0,
                                                 inputPointers.data(),
                                                 2,
                                                 nullptr,
                                                 0,
                                                 nullptr,
                                                 &step,
                                                 outputPointers.data(),
                                                 commandPointers.data())
                    == BTS_NAVIGATION_SUCCESS
                && step.status != BTS_PATH_SUCCESS && step.output_count == 0
                && next[0].position.x == 777,
            "C group mismatch publishes no partial next states");
    observed[1].position.y = originalY;
    bool complete = false;
    for (std::size_t point = 0; point + 2 < points.size(); ++point) {
        require(bts_navigation_moving_formation_step(result,
                                                     point,
                                                     inputPointers.data(),
                                                     2,
                                                     nullptr,
                                                     0,
                                                     nullptr,
                                                     &step,
                                                     outputPointers.data(),
                                                     commandPointers.data())
                        == BTS_NAVIGATION_SUCCESS
                    && step.status == BTS_PATH_SUCCESS && step.output_count == 2
                    && step.next_point == point + 1,
                "C executes whole native group after original support owner closes");
        require(next[0].position.x == points[point + 1].position.x
                    && next[0].position.y == points[point + 1].position.y,
                "C forecast/live exact positions");
        observed = next;
        complete = step.completed != 0;
    }
    require(complete, "C common physical endpoint");
    BtsCancellationToken* token{};
    require(bts_navigation_cancellation_create(&token) == BTS_NAVIGATION_SUCCESS
                && bts_navigation_cancellation_cancel(token) == BTS_NAVIGATION_SUCCESS,
            "C cancellation token");
    BtsExecutionControl control{sizeof(control), BTS_NATIVE_STRUCT_VERSION_1, nullptr, token, 0};
    next[0].position.x = 555;
    require(bts_navigation_moving_formation_step(result,
                                                 0,
                                                 inputPointers.data(),
                                                 2,
                                                 nullptr,
                                                 0,
                                                 &control,
                                                 &step,
                                                 outputPointers.data(),
                                                 nullptr)
                    == BTS_NAVIGATION_SUCCESS
                && step.status == BTS_PATH_CANCELLED && step.output_count == 0
                && next[0].position.x == 555,
            "C cancellation wins before native allocation or observation validation");
    bts_navigation_cancellation_destroy(token);
    control.cancellation = nullptr;
    BtsRetainedBudget* budget{};
    require(bts_navigation_retained_budget_create(1, &budget) == BTS_NAVIGATION_SUCCESS,
            "tiny shared quota");
    control.memory_budget = budget;
    require(bts_navigation_moving_formation_step(result,
                                                 0,
                                                 inputPointers.data(),
                                                 2,
                                                 nullptr,
                                                 0,
                                                 &control,
                                                 &step,
                                                 outputPointers.data(),
                                                 nullptr)
                    == BTS_NAVIGATION_BUDGET_EXCEEDED
                && next[0].position.x == 555,
            "C transport admission refuses before copying member arrays");
    bts_navigation_retained_budget_destroy(budget);
    bts_navigation_moving_formation_destroy(result);
    BtsRetainedBudgetInfo released{sizeof(released), BTS_NATIVE_STRUCT_VERSION_1, 0, 0};
    require(bts_navigation_retained_budget_info(programBudget, &released) == BTS_NAVIGATION_SUCCESS
                && released.used_bytes == 0,
            "program ledger A released after result destruction");
    bts_navigation_retained_budget_destroy(programBudget);
}
} // namespace
int main() {
    try {
        contracts();
        std::cout << "Moving formation ABI contracts passed\n";
        return 0;
    } catch (const std::exception& failure) {
        std::cerr << failure.what() << '\n';
        return 1;
    }
}
