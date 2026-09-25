#include <beyond_the_stars/motion/actions/navigation_action_schedule.h>
#include <beyond_the_stars/motion/actions/navigation_action_trajectory.h>
#include <beyond_the_stars/motion/actions/navigation_reserved_action.h>
#include <beyond_the_stars/motion/control/navigation_reservation_execution.h>
#include <beyond_the_stars/motion/control/navigation_reservation_recovery.h>
#include <beyond_the_stars/native_api.h>
#include <beyond_the_stars/planning/coordination/navigation_reservations.h>
#include <beyond_the_stars/planning/core/navigation_domain_route.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <future>
#include <iostream>
#include <limits>
#include <memory>
#include <stdexcept>
#include <vector>
using namespace beyond_the_stars;
namespace {
void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
struct CallbackState {
    std::atomic<int> calls;
    int retains{}, releases{};
    bool invalid{};
};
void BTS_NATIVE_CALL retain(void* value) {
    ++static_cast<CallbackState*>(value)->retains;
}
void BTS_NATIVE_CALL release(void* value) {
    ++static_cast<CallbackState*>(value)->releases;
}
BtsNavigationStatus BTS_NATIVE_CALL sample(void* value, float seconds, BtsMovementState* output) {
    auto& state = *static_cast<CallbackState*>(value);
    ++state.calls;
    *output = BTS_MOVEMENT_STATE_INIT;
    output->position = {seconds * seconds, 0, 0};
    output->velocity = {2 * seconds, 0, 0};
    output->acceleration = {2, 0, 0};
    if (state.invalid)
        output->position.x = std::numeric_limits<float>::quiet_NaN();
    return BTS_NAVIGATION_SUCCESS;
}
void callbacks() {
    CallbackState state;
    BtsActionTrajectoryCallbacks config{
        sizeof(config), BTS_NATIVE_STRUCT_VERSION_1, 2, 0, &state, &sample, &retain, &release};
    BtsActionTrajectory* curve = nullptr;
    require(bts_action_trajectory_custom(&config, &curve) == BTS_NAVIGATION_SUCCESS && curve
                && state.retains == 1 && state.calls == 0,
            "custom curve retained without sampling");
    BtsMotionScheduleSettings preview = BTS_MOTION_SCHEDULE_SETTINGS_INIT;
    preview.goal_hold_seconds = 0;
    BtsMovementState terminal = BTS_MOVEMENT_STATE_INIT;
    std::uint64_t count = 99, steps = 99;
    std::uint32_t status = 99;
    require(bts_action_trajectory_schedule(
                curve, 0, &preview, nullptr, 0, &count, &terminal, &steps, &status)
                    == BTS_NAVIGATION_BUDGET_EXCEEDED
                && state.calls == 0 && count == 99,
            "preview capacity checked before host callback or output writes");
    BtsMovementState out = BTS_MOVEMENT_STATE_INIT;
    require(bts_action_trajectory_sample(curve, -1, &out) == BTS_NAVIGATION_INVALID_ARGUMENT
                && state.calls == 0,
            "invalid time does not call host");
    require(bts_action_trajectory_sample(curve, .5F, &out) == BTS_NAVIGATION_SUCCESS
                && out.position.x == .25F && out.velocity.x == 1,
            "custom analytic state");
    state.invalid = true;
    require(bts_action_trajectory_sample(curve, 1, &out) == BTS_NAVIGATION_INVALID_ARGUMENT
                && out.position.x == .25F,
            "invalid host sample cannot publish");
    state.invalid = false;
    std::vector<std::future<bool>> workers;
    workers.reserve(4);
    for (int i = 0; i < 4; ++i)
        workers.push_back(std::async(std::launch::async, [curve] {
            for (int j = 0; j < 100; ++j) {
                BtsMovementState value = BTS_MOVEMENT_STATE_INIT;
                if (bts_action_trajectory_sample(curve, 1, &value) != BTS_NAVIGATION_SUCCESS
                    || value.position.x != 1)
                    return false;
            }
            return true;
        }));
    for (auto& worker : workers)
        require(worker.get(), "parallel host samples");
    bts_action_trajectory_destroy(curve);
    require(state.releases == 1, "custom curve released exactly once");
    config.release = nullptr;
    require(bts_action_trajectory_custom(&config, &curve) == BTS_NAVIGATION_INVALID_ARGUMENT
                && !curve && state.retains == 1,
            "unpaired ownership rejected before retain");
    config.retain = nullptr;
    require(bts_action_trajectory_custom(&config, &curve) == BTS_NAVIGATION_INVALID_ARGUMENT
                && !curve && state.retains == 1,
            "non-null host data requires ownership hooks");
}
void schedules() {
    const auto arc = makeActionTrajectory({}, {4, 0, 0}, 0, [](auto& p) {
        p.motion(NavigationTransitionMotion::ballistic)
            .durationSeconds(2)
            .gravity({0, 0, -2})
            .entryDirection(Vec3{1, 0, 1}.normalized())
            .maximumSpeed(3);
    });
    auto config = NavigationMotionScheduleSettings{}.start(10).step(.1F).steps(40).hold(0);
    const auto schedule = buildActionSchedule(*arc, .5F, config);
    require(schedule.status == PathStatus::success && schedule.points.front().seconds == 10
                && schedule.terminal.velocity == Vec3{2, 0, -2},
            "resume keeps pre-contact state");
    NavigationReservations table;
    require(table.advance(1, 0) == ReservationStatus::success, "table generation");
    require(table.reserve(1, 1, .1F, schedule.points).status == ReservationStatus::success,
            "action points admitted by ordinary reservation table");
    float elapsed = .5F;
    Vec3 previous = arc->sample(elapsed)->position;
    for (std::size_t i = 1; i < schedule.points.size(); ++i) {
        const auto next = advanceActionTrajectory(*arc, elapsed, config.timeStep);
        require(next && next->state.position == schedule.points[i].position,
                "forecast and playback are identical");
        require(table.checkStep(1,
                                1,
                                .1F,
                                {previous, schedule.points[i - 1].seconds},
                                {next->state.position, schedule.points[i].seconds})
                        .status
                    == ReservationStatus::success,
                "every action tick stays in reserved tube");
        elapsed = next->elapsedSeconds;
        previous = next->state.position;
    }
    require(elapsed == arc->duration(), "playback reaches exact endpoint");
    require(table.reserve(1, 2, .1F, schedule.points).status == ReservationStatus::conflict,
            "overlapping actions conflict");
    require(buildActionSchedule(*arc, 0, config.hold(1)).points.empty(),
            "moving landing cannot fabricate a stationary hold");
    const auto limited = buildActionSchedule(*arc, 0, config.hold(0).steps(1));
    require(limited.status == PathStatus::budgetExceeded && limited.points.empty(),
            "budget failure never publishes a partial action");
    require(!advanceActionTrajectory(*arc, 0, 0) && !advanceActionTrajectory(*arc, -1, .1F),
            "invalid playback clock");
    require(!NavigationReservationRecoverySettings{}.hold(0).valid(),
            "group recovery still requires occupied goals");
}
void reservedPlayback() {
    const auto arc = makeActionTrajectory({}, {4, 0, 0}, 0, [](auto& p) {
        p.motion(NavigationTransitionMotion::ballistic)
            .durationSeconds(2)
            .gravity({0, 0, -2})
            .entryDirection(Vec3{2, 0, 2}.normalized())
            .maximumSpeed(3);
    });
    require(!!arc, "reserved ballistic curve");
    auto table = std::make_shared<NavigationReservations>();
    require(table->advance(1, 10) == ReservationStatus::success, "action clock");
    const Vec3 offset{0, 0, 1};
    const auto schedule = buildActionSchedule(
        *arc, 0, NavigationMotionScheduleSettings{}.start(10).step(.25F).hold(0).offset(offset));
    require(schedule.status == PathStatus::success
                && table->reserve(1, 1, .3F, schedule.points).status == ReservationStatus::success,
            "action admitted");
    auto execution = NavigationReservationExecution{}.source(table).owner(1, 1).body(.2F, offset);
    float elapsed = 0;
    auto observed = *arc->sample(0);
    require(!executeReservedAction(*arc, 0, execution, observed, 1).step,
            "a long tick cannot skip a curved reserved interval");
    for (std::size_t i = 1; i < schedule.points.size(); ++i) {
        require(table->advance(1, schedule.points[i - 1].seconds) == ReservationStatus::success,
                "advance absolute action clock");
        auto deviated = observed;
        deviated.position.y += 2;
        const auto refused = executeReservedAction(*arc, elapsed, execution, deviated, .25F);
        require(!refused.step && refused.reservation.status == ReservationStatus::conflict,
                "observed deviation publishes no executable action tick");
        const auto allowed = executeReservedAction(*arc, elapsed, execution, observed, .25F);
        require(allowed.step && allowed.reservation.status == ReservationStatus::success,
                "refusal leaves original tick usable");
        require(allowed.step->state.position + offset == schedule.points[i].position,
                "reserved execution is identical to forecast");
        elapsed = allowed.step->elapsedSeconds;
        observed = allowed.step->state;
    }
    require(elapsed == arc->duration() && observed.velocity.z < 0,
            "reserved playback preserves landing momentum");
    require(!executeReservedAction(*arc, elapsed, execution, observed, .25F).step,
            "completed trajectory requires explicit contact/continuation");
    const auto stale = executeReservedAction(*arc, 0, execution.owner(2, 1), observed, .25F);
    require(!stale.step && stale.reservation.status == ReservationStatus::stale,
            "stale reservation cannot execute action");
}
void contracts() {
    const auto arc = makeActionTrajectory({}, {4, 0, 0}, 0, [](auto& p) {
        p.motion(NavigationTransitionMotion::ballistic)
            .durationSeconds(2)
            .gravity({0, 0, -2})
            .entryDirection(Vec3{2, 0, 2}.normalized())
            .maximumSpeed(3);
    });
    require(arc && arc->duration() == 2, "ballistic envelope");
    require(arc->sample(1)->position == Vec3{2, 0, 1} && arc->sample(1)->velocity == Vec3{2, 0, 0},
            "analytic apex");
    require(arc->sample(2)->position == Vec3{4, 0, 0} && arc->sample(2)->velocity == Vec3{2, 0, -2},
            "landing keeps pre-contact momentum");
    require(!arc->sample(-1) && !arc->sample(3)
                && !arc->sample(std::numeric_limits<float>::quiet_NaN()),
            "invalid time is refused");
    const auto rotated = makeActionTrajectory({}, {0, 4, 0}, 0, [](auto& p) {
        p.motion(NavigationTransitionMotion::ballistic)
            .durationSeconds(2)
            .gravity({-2, 0, 0})
            .entryDirection(Vec3{2, 2, 0}.normalized())
            .maximumSpeed(3);
    });
    require(rotated && rotated->sample(1)->position == Vec3{1, 2, 0}, "host-neutral gravity");
    NavigationTransitionConstraint guide;
    guide.motion = NavigationTransitionMotion::guided;
    guide.maximumSpeed = 1;
    guide.guidePoints = {{}, {}, {1, 0, 0}, {1, 0, 0}, {1, 1, 0}};
    const auto rail = makeActionTrajectory({}, {1, 1, 0}, guide, 5);
    require(rail && rail->duration() == 2 && rail->sample(1)->velocity == Vec3{0, 1, 0},
            "duplicate knots and right-sided tangent");
    require(!makeActionTrajectory({}, {1, 1, 0}, guide, 4), "bounded guide storage");
    require(!makeActionTrajectory({}, {2, 1, 0}, guide, 5), "exact authored endpoints");
    guide.duration = 1;
    require(!makeActionTrajectory({}, {1, 1, 0}, guide, 5), "rail cannot exceed speed envelope");
    guide.duration = 2;
    guide.entryDirection = {-1, 0, 0};
    guide.directionToleranceRadians = .1F;
    require(!makeActionTrajectory({}, {1, 1, 0}, guide, 5), "rail direction contract");
    require(!makeActionTrajectory({}, {1, 0, 0}, NavigationTransitionConstraint{}, 0),
            "unconstrained action needs host forecast");
    std::vector<std::future<bool>> workers;
    workers.reserve(8);
    for (int i = 0; i < 8; ++i)
        workers.push_back(std::async(std::launch::async, [arc, rail] {
            for (int j = 0; j < 1000; ++j)
                if (arc->sample(1)->position != Vec3{2, 0, 1}
                    || rail->sample(.5F)->position != Vec3{.5F, 0, 0})
                    return false;
            return true;
        }));
    for (auto& worker : workers)
        require(worker.get(), "immutable concurrent sampling");
}
void abi() {
    BtsMotionPlanActionInfo action = BTS_MOTION_PLAN_ACTION_INFO_INIT;
    action.motion = BTS_NAVIGATION_TRANSITION_GUIDED;
    action.maximum_speed = 1;
    action.takeoff = {0, 0, 0};
    action.landing = {1, 0, 0};
    action.guide_point_count = 2;
    BtsVec3 guide[] = {{0, 0, 0}, {1, 0, 0}};
    BtsActionTrajectory* curve = nullptr;
    float duration = -1;
    require(bts_action_trajectory_create(&action, guide, 1, &curve, &duration)
                    == BTS_NAVIGATION_BUDGET_EXCEEDED
                && !curve && duration == -1,
            "ABI budget publishes no curve");
    require(bts_action_trajectory_create(&action, guide, 2, &curve, &duration)
                    == BTS_NAVIGATION_SUCCESS
                && curve && duration == 1,
            "ABI create");
    guide[1] = {100, 0, 0};
    BtsMovementState out = BTS_MOVEMENT_STATE_INIT;
    require(bts_action_trajectory_sample(curve, .5F, &out) == BTS_NAVIGATION_SUCCESS
                && out.position.x == .5F && out.velocity.x == 1,
            "ABI owns guide storage");
    require(bts_action_trajectory_sample(curve, 2, &out) == BTS_NAVIGATION_INVALID_ARGUMENT
                && out.position.x == .5F,
            "ABI invalid sample leaves output");
    BtsReservationSettings settings = BTS_RESERVATION_SETTINGS_INIT;
    BtsReservations* table = nullptr;
    std::uint32_t status = 99;
    BtsReservationConflict conflict = BTS_RESERVATION_CONFLICT_INIT;
    const BtsTimedPoint points[] = {{{0, 0, 0}, 0, 0}, {{1, 0, 0}, 0, 1}};
    require(bts_navigation_reservations_create(&settings, &table) == BTS_NAVIGATION_SUCCESS
                && bts_navigation_reservations_advance(table, 1, 0, &status)
                       == BTS_NAVIGATION_SUCCESS
                && bts_navigation_reservations_reserve(table, 1, 1, .2F, points, 2, &conflict)
                       == BTS_NAVIGATION_SUCCESS,
            "ABI reservation table");
    BtsMovementState observed = BTS_MOVEMENT_STATE_INIT;
    observed.position.x = 10;
    const BtsVec3 offset{};
    float elapsed = 17;
    require(bts_action_trajectory_reserved_step(
                curve, 0, table, 1, 1, .1F, &offset, &observed, .5F, &out, &elapsed, &conflict)
                    == BTS_NAVIGATION_SUCCESS
                && conflict.status == static_cast<std::uint32_t>(ReservationStatus::conflict)
                && out.position.x == .5F && elapsed == 17,
            "ABI rejected action preserves all proposal outputs");
    observed.position.x = 0;
    require(bts_action_trajectory_reserved_step(
                curve, 0, table, 1, 1, .1F, &offset, &observed, .5F, &out, &elapsed, &conflict)
                    == BTS_NAVIGATION_SUCCESS
                && conflict.status == static_cast<std::uint32_t>(ReservationStatus::success)
                && out.position.x == .5F && elapsed == .5F,
            "ABI accepted action publishes proposal after refusal");
    bts_navigation_reservations_destroy(table);
    bts_action_trajectory_destroy(curve);
    action.motion = 999;
    require(bts_action_trajectory_create(&action, guide, 2, &curve, &duration)
                    == BTS_NAVIGATION_INVALID_ARGUMENT
                && !curve,
            "ABI unknown motion is invalid");
    action.motion = BTS_NAVIGATION_TRANSITION_UNCONSTRAINED;
    action.guide_point_count = 0;
    require(bts_action_trajectory_create(&action, nullptr, 0, &curve, &duration)
                    == BTS_NAVIGATION_NOT_SUPPORTED
                && !curve,
            "ABI unconstrained action is explicitly unsupported");
}
} // namespace
int main() {
    try {
        contracts();
        schedules();
        reservedPlayback();
        callbacks();
        abi();
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
