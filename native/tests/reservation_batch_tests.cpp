#include <beyond_the_stars/native_api.h>
#include <beyond_the_stars/planning/coordination/navigation_reservations.h>
#include <beyond_the_stars/planning/coordination/reservation_batch_scheduler.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <exception>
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
auto hold(float x) {
    return std::array{NavigationTimedPoint{{x, 0, 0}, 0}, NavigationTimedPoint{{x, 0, 0}, 4}};
}
void nativeBatch() {
    NavigationReservations table(NavigationReservationSettings{}.agents(3).points(6));
    require(table.advance(1, 0) == ReservationStatus::success, "generation");
    const auto left = hold(-2), right = hold(2), middle = hold(0);
    const std::array initial{NavigationReservationRequest{1, .2F, left},
                             NavigationReservationRequest{2, .2F, right}};
    require(table.reserveAll(1, initial).status == ReservationStatus::success, "group accepted");
    require(table.reserve(1, 1, .2F, right).status == ReservationStatus::conflict,
            "sequential replacement conflicts with old peer");
    const std::array exchange{NavigationReservationRequest{1, .2F, right},
                              NavigationReservationRequest{2, .2F, left}};
    require(table.reserveAll(1, exchange).status == ReservationStatus::success,
            "group checked against new peers only");
    require(table.check(1, 3, .2F, right).otherAgent == 1, "new ownership published");
    const std::array collision{NavigationReservationRequest{1, .2F, middle},
                               NavigationReservationRequest{2, .2F, middle}};
    require(table.reserveAll(1, collision).status == ReservationStatus::conflict,
            "intra-group conflict refused");
    require(table.check(1, 3, .2F, right).otherAgent == 1
                && table.check(1, 3, .2F, middle).status == ReservationStatus::success,
            "failed group leaves no first-agent fragment");
    const std::array duplicate{exchange[0], exchange[0]};
    require(table.reserveAll(1, duplicate).status == ReservationStatus::invalidRequest,
            "duplicate owner refused");
    require(table.reserve(1, 3, .2F, middle).status == ReservationStatus::success,
            "untouched reservation");
    const std::array hitOther{NavigationReservationRequest{1, .2F, middle}};
    require(table.reserveAll(1, hitOther).otherAgent == 3 && table.info().points == 6,
            "untouched peer blocks group");
    const std::array four{initial[0], initial[1], hitOther[0], hitOther[0]};
    require(table.reserveAll(1, four).status == ReservationStatus::budgetExceeded
                && table.info().agents == 3,
            "oversized group rejected before publication");
    require(table.reserveAll(2, {}).status == ReservationStatus::stale,
            "empty group still checks generation");
    require(table.reserveAll(1, {}).status == ReservationStatus::success
                && table.info().agents == 3,
            "empty group preserves table");
}
void cancelledPriorityPublication() {
    NavigationReservations table;
    require(table.advance(1, 0) == ReservationStatus::success, "priority cancellation clock");
    const auto original = hold(-2);
    require(table.reserve(1, 1, .2F, original).status == ReservationStatus::success,
            "original allocation");
    std::vector<NavigationTimedPoint> points{{{0, 0, 0}, 0}, {{2, 0, 0}, 1}, {{2, 0, 0}, 2}};
    const std::array requests{coordination_detail::MutableReservationRequest{1, .2F, &points}};
    std::size_t checks{};
    const auto cancelled = coordination_detail::ReservationBatchScheduler::schedule(
        table, 1, requests, .03125, 32, 2, [&] { return ++checks < 2; });
    require(cancelled.status == ReservationStatus::invalidRequest && checks == 2,
            "resource control rechecked immediately before priority publication");
    require(table.sample(1, 1, 0).position == original.front().position
                && points.back().seconds == 2 && table.info().points == 2,
            "late cancellation preserves table and caller output");
}
void executionContracts() {
    NavigationReservations table;
    require(table.advance(1, 0) == ReservationStatus::success, "execution generation");
    const std::array route{NavigationTimedPoint{{0, 0, 0}, 1},
                           NavigationTimedPoint{{0, 0, 0}, 2},
                           NavigationTimedPoint{{2, 2, 0}, 4},
                           NavigationTimedPoint{{4, 0, 0}, 6}};
    require(table.reserve(1, 1, .5F, route).status == ReservationStatus::success, "route");
    const auto wait = table.sample(1, 1, 1.5);
    const auto travel = table.sample(1, 1, 3);
    const auto corner = table.sample(1, 1, 4);
    const auto end = table.sample(1, 1, 6);
    require(wait.status == ReservationStatus::success && wait.velocity.lengthSquared() == 0
                && wait.nextSeconds == 2 && wait.radius == .5F,
            "wait sample");
    require(travel.position.x == 1 && travel.position.y == 1 && travel.velocity.y == 1
                && corner.velocity.y == -1 && corner.nextSeconds == 6,
            "right continuous interpolation");
    require(end.position.x == 4 && end.velocity.lengthSquared() == 0 && end.nextSeconds == 6,
            "terminal sample");
    require(table.sample(1, 1, .5).status == ReservationStatus::invalidRequest
                && table.sample(1, 1, 7).status == ReservationStatus::invalidRequest
                && table.sample(1, 2, 3).status == ReservationStatus::invalidRequest
                && table.sample(1, 1, std::numeric_limits<double>::quiet_NaN()).status
                       == ReservationStatus::invalidRequest,
            "missing and out-of-range samples");
    require(table.checkStep(1, 1, .5F, route[1], route[2]).status == ReservationStatus::success,
            "exact segment admitted");
    // Both frame endpoints match. Only inspection of the interior knot catches this shortcut.
    const auto shortcut = table.checkStep(1, 1, .4F, route[1], route[3]);
    require(shortcut.status == ReservationStatus::conflict && shortcut.otherAgent == 0
                && shortcut.seconds == 4,
            "intermediate deviation detected");
    require(table.checkStep(1, 1, .25F, {{0, 0, .125F}, 2}, {{2, 2, .125F}, 4}).status
                == ReservationStatus::success,
            "bounded tracking tolerance");
    require(table.checkStep(1, 1, .5F, {{0, 0, .125F}, 2}, {{2, 2, .125F}, 4}).status
                == ReservationStatus::conflict,
            "unreserved offset refused");
    require(table.checkStep(1, 1, .6F, route[1], route[2]).status == ReservationStatus::conflict,
            "larger body refused");
    require(table.checkStep(1, 1, .5F, route[2], route[1]).status
                == ReservationStatus::invalidRequest,
            "backwards interval refused");
    require(table.advance(1, 3) == ReservationStatus::success
                && table.sample(1, 1, 2).status == ReservationStatus::invalidRequest
                && table.sample(1, 1, 3).status == ReservationStatus::success,
            "clock bounds samples");
    require(table.advance(2, 3) == ReservationStatus::success
                && table.sample(1, 1, 4).status == ReservationStatus::stale
                && table.checkStep(1, 1, .5F, route[2], route[3]).status == ReservationStatus::stale
                && table.sample(2, 1, 4).status == ReservationStatus::invalidRequest,
            "world edit invalidates execution");
}
void abiBatch() {
    BtsReservationSettings settings = BTS_RESERVATION_SETTINGS_INIT;
    settings.maximum_agents = 2;
    settings.maximum_points = 4;
    BtsReservations* table{};
    require(bts_navigation_reservations_create(&settings, &table) == BTS_NAVIGATION_SUCCESS,
            "C create");
    const std::unique_ptr<BtsReservations, decltype(&bts_navigation_reservations_destroy)> owner{
        table, &bts_navigation_reservations_destroy};
    std::uint32_t status{};
    require(bts_navigation_reservations_advance(table, 1, 0, &status) == BTS_NAVIGATION_SUCCESS
                && status == BTS_RESERVATION_SUCCESS,
            "C clock");
    const std::array left{BtsTimedPoint{{-2, 0, 0}, 0, 0}, BtsTimedPoint{{-2, 0, 0}, 0, 4}};
    const std::array right{BtsTimedPoint{{2, 0, 0}, 0, 0}, BtsTimedPoint{{2, 0, 0}, 0, 4}};
    const std::array requests{BtsReservationRequest{1, .2F, 0, left.data(), 2},
                              BtsReservationRequest{2, .2F, 0, right.data(), 2}};
    BtsReservationConflict conflict = BTS_RESERVATION_CONFLICT_INIT;
    require(bts_navigation_reservations_reserve_all(table, 1, requests.data(), 2, &conflict)
                    == BTS_NAVIGATION_SUCCESS
                && conflict.status == BTS_RESERVATION_SUCCESS,
            "C group accepted");
    BtsReservationSample sample = BTS_RESERVATION_SAMPLE_INIT;
    require(bts_navigation_reservations_sample(table, 1, 1, 2, &sample) == BTS_NAVIGATION_SUCCESS
                && sample.status == BTS_RESERVATION_SUCCESS && sample.position.x == -2
                && sample.radius == .2F && sample.next_seconds == 4,
            "C sample");
    require(bts_navigation_reservations_check_step(table, 1, 1, .2F, &left[0], &left[1], &conflict)
                    == BTS_NAVIGATION_SUCCESS
                && conflict.status == BTS_RESERVATION_SUCCESS,
            "C tracking");
    require(bts_navigation_reservations_check_step(table, 1, 1, .2F, &left[0], &right[1], &conflict)
                    == BTS_NAVIGATION_SUCCESS
                && conflict.status == BTS_RESERVATION_CONFLICT,
            "C deviation");
    auto oversized = requests;
    oversized[1].point_count = 1000000;
    require(bts_navigation_reservations_reserve_all(table, 1, oversized.data(), 2, &conflict)
                    == BTS_NAVIGATION_SUCCESS
                && conflict.status == BTS_RESERVATION_BUDGET_EXCEEDED,
            "C point quota precedes payload access");
    require(bts_navigation_reservations_reserve_all(table, 2, oversized.data(), 2, &conflict)
                    == BTS_NAVIGATION_SUCCESS
                && conflict.status == BTS_RESERVATION_STALE,
            "stale group precedence");
}
void brakingAbiPrefixes() {
    BtsNavigationEngineCreateInfo creation = BTS_NAVIGATION_ENGINE_CREATE_INFO_INIT;
    BtsNavigationEngine* engine{};
    require(bts_navigation_engine_create(&creation, &engine) == BTS_NAVIGATION_SUCCESS,
            "prefix engine");
    const std::unique_ptr<BtsNavigationEngine, decltype(&bts_navigation_engine_destroy)>
        engineOwner{engine, &bts_navigation_engine_destroy};
    BtsReservationSettings limits = BTS_RESERVATION_SETTINGS_INIT;
    BtsReservations* table{};
    require(bts_navigation_reservations_create(&limits, &table) == BTS_NAVIGATION_SUCCESS,
            "prefix table");
    const std::unique_ptr<BtsReservations, decltype(&bts_navigation_reservations_destroy)>
        tableOwner{table, &bts_navigation_reservations_destroy};
    BtsReservationRecoveryObservation observation{};
    observation.observed = BTS_MOVEMENT_STATE_INIT;
    BtsReservationRecoverySettings recovery = BTS_RESERVATION_RECOVERY_SETTINGS_INIT;
    recovery.maximum_points = 2;
    std::array<BtsTimedPoint, 2> points{};
    BtsReservationRecoverySchedule schedule{};
    BtsReservationRecoveryInfo info = BTS_RESERVATION_RECOVERY_INFO_INIT;
    const auto recover = [&] {
        return bts_navigation_engine_recover_reservations(engine,
                                                          table,
                                                          &observation,
                                                          1,
                                                          &recovery,
                                                          &schedule,
                                                          1,
                                                          points.data(),
                                                          points.size(),
                                                          &info);
    };
    recovery.struct_size = offsetof(BtsReservationRecoverySettings, braking);
    recovery.braking = recovery.reserved3 = 99;
    require(recover() == BTS_NAVIGATION_SUCCESS && info.path_status == BTS_PATH_INVALID_REQUEST,
            "old recovery prefix ignores unavailable extension and reaches handle validation");
    recovery.struct_size += 4;
    require(recover() == BTS_NAVIGATION_INVALID_ARGUMENT, "partial recovery extension refused");
    recovery.struct_size = sizeof(recovery);
    require(recover() == BTS_NAVIGATION_INVALID_ARGUMENT, "unknown recovery flags refused");
    recovery.braking = 1;
    recovery.reserved3 = 0;
    require(recover() == BTS_NAVIGATION_SUCCESS, "full braking recovery extension accepted");
    recovery.struct_size = offsetof(BtsReservationRecoverySettings, delay_departure);
    recovery.delay_departure = recovery.reserved4 = 99;
    require(recover() == BTS_NAVIGATION_SUCCESS, "ABI 1.82 ignores the absent delay extension");
    recovery.struct_size += 4;
    require(recover() == BTS_NAVIGATION_INVALID_ARGUMENT, "partial delay extension refused");
    recovery.struct_size = sizeof(recovery);
    require(recover() == BTS_NAVIGATION_INVALID_ARGUMENT, "unknown delay flags refused");
    recovery.delay_departure = 1;
    recovery.reserved4 = 0;
    require(recover() == BTS_NAVIGATION_SUCCESS, "full departure delay extension accepted");
    recovery.struct_size = offsetof(BtsReservationRecoverySettings, maximum_priority_orders);
    recovery.maximum_priority_orders = 0;
    require(recover() == BTS_NAVIGATION_SUCCESS, "ABI 1.84 ignores absent order quota");
    recovery.struct_size += 4;
    require(recover() == BTS_NAVIGATION_INVALID_ARGUMENT, "partial order extension refused");
    recovery.struct_size = sizeof(recovery);
    require(recover() == BTS_NAVIGATION_INVALID_ARGUMENT, "zero order quota refused");
    recovery.maximum_priority_orders = 2;
    require(recover() == BTS_NAVIGATION_SUCCESS, "full priority extension accepted");
    BtsTrafficSettings traffic = BTS_TRAFFIC_SETTINGS_INIT;
    BtsTrafficInfo decision = BTS_TRAFFIC_INFO_INIT;
    BtsReservationRecoveryInfo candidateInfo = BTS_RESERVATION_RECOVERY_INFO_INIT;
    BtsReservationRecoverySchedule candidateSchedule{};
    std::array<BtsTimedPoint, 2> candidatePoints{};
    BtsReservationRecoveryBuffer current = BTS_RESERVATION_RECOVERY_BUFFER_INIT;
    current.schedules = &schedule;
    current.schedule_capacity = 1;
    current.points = points.data();
    current.point_capacity = points.size();
    current.info = &info;
    auto candidate = current;
    candidate.schedules = &candidateSchedule;
    candidate.points = candidatePoints.data();
    candidate.info = &candidateInfo;
    const auto compare = [&] {
        return bts_navigation_engine_reconsider_reservations(
            engine, table, &observation, 1, &traffic, &recovery, &current, &candidate, &decision);
    };
    info.failed_agent = candidateInfo.failed_agent = 919;
    for (auto* buffer : {&current, &candidate}) {
        buffer->point_capacity = 1;
        require(compare() == BTS_NAVIGATION_BUDGET_EXCEEDED && info.failed_agent == 919
                    && candidateInfo.failed_agent == 919,
                "both traffic capacities checked before mutation or any output write");
        buffer->point_capacity = 2;
        buffer->struct_size = 8;
        require(compare() == BTS_NAVIGATION_INVALID_ARGUMENT,
                "partial traffic output descriptor refused");
        buffer->struct_size = sizeof(*buffer);
    }
    require(compare() == BTS_NAVIGATION_SUCCESS && decision.decision == BTS_TRAFFIC_FAILED
                && decision.status == BTS_PATH_INVALID_REQUEST,
            "traffic transport returns typed engine refusal");
    BtsFormationSettings formation = BTS_FORMATION_SETTINGS_INIT;
    BtsFormationInfo placement = BTS_FORMATION_INFO_INIT;
    BtsFormationAssignment assignment{};
    assignment.agent = 919;
    BtsPluginTransform frame{{0, 0, 0}, {1, 0, 0}, {0, 0, 1}};
    const auto form = [&](uint64_t capacity) {
        return bts_navigation_engine_navigate_formation(engine,
                                                        table,
                                                        &observation,
                                                        1,
                                                        &frame,
                                                        &formation,
                                                        nullptr,
                                                        0,
                                                        &recovery,
                                                        &placement,
                                                        &assignment,
                                                        capacity,
                                                        &schedule,
                                                        1,
                                                        points.data(),
                                                        points.size(),
                                                        &info);
    };
    require(form(0) == BTS_NAVIGATION_BUDGET_EXCEEDED && assignment.agent == 919,
            "formation capacity admitted before handle resolution or output writes");
    require(form(1) == BTS_NAVIGATION_SUCCESS && placement.status == BTS_PATH_INVALID_REQUEST
                && info.path_status == BTS_PATH_INVALID_REQUEST && assignment.agent == 919,
            "formation transport returns typed failure without partial assignments");
    BtsMotionScheduleSettings preview = BTS_MOTION_SCHEDULE_SETTINGS_INIT;
    BtsMovementState terminal = BTS_MOVEMENT_STATE_INIT;
    std::uint64_t count{}, steps{};
    std::uint32_t status{};
    const auto predict = [&] {
        return bts_navigation_engine_reservation_trajectory(engine,
                                                            &observation.agent,
                                                            &observation.observed,
                                                            &preview,
                                                            points.data(),
                                                            points.size(),
                                                            &count,
                                                            &terminal,
                                                            &steps,
                                                            &status);
    };
    preview.struct_size = offsetof(BtsMotionScheduleSettings, braking);
    preview.braking = preview.reserved3 = 99;
    require(predict() == BTS_NAVIGATION_SUCCESS && status == BTS_PATH_INVALID_REQUEST,
            "old preview prefix remains readable");
    preview.struct_size += 4;
    require(predict() == BTS_NAVIGATION_INVALID_ARGUMENT, "partial preview extension refused");
    preview.struct_size = sizeof(preview);
    require(predict() == BTS_NAVIGATION_INVALID_ARGUMENT, "unknown preview flags refused");
    preview.braking = 1;
    preview.reserved3 = 0;
    require(predict() == BTS_NAVIGATION_SUCCESS, "full braking preview extension accepted");
}
} // namespace
int main() {
    try {
        nativeBatch();
        cancelledPriorityPublication();
        executionContracts();
        abiBatch();
        brakingAbiPrefixes();
        std::cout << "Atomic reservation group contracts passed\n";
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
