#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/motion/constraints/stationary_sphere_chord.h>
#include <rgn/native_api.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/coordination/navigation_reservations.h>
#include <rgn/planning/coordination/reservation_batch_scheduler.h>

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <iostream>
#include <limits>
#include <memory>
#include <span>
#include <stdexcept>
#include <vector>

using namespace rgn;
namespace {
void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
auto hold(float x) {
    return std::array{NavigationTimedPoint{{x, 0, 0}, 0}, NavigationTimedPoint{{x, 0, 0}, 4}};
}
void closedSpatialContacts() {
    // A straight affine trajectory has the same closed spatial contacts whether
    // its middle point is retained or omitted. These fixtures exercise public
    // table admission, not an alternative floating-point distance formula.
    for (float extent : {1.F, 3.F, 7.F, 11.F})
        for (float radius : {.3F, 1.e-8F, 1.e-15F})
            for (bool split : {false, true})
                for (bool vertical : {false, true})
                    for (float direction : {-1.F, 1.F})
                        for (float offset : {0.F, 48.F})
                            for (double clock : {0., 128.}) {
                                const auto point = [&](float x, float y) {
                                    x = offset + direction * x;
                                    return vertical ? Vec3{-y, x, 8} : Vec3{x, y, 8};
                                };
                                const double dt = static_cast<double>(1.F / 60.F);
                                const std::array raw{
                                    NavigationTimedPoint{point(-extent, 0), clock},
                                    NavigationTimedPoint{point(0, 0), clock + dt},
                                    NavigationTimedPoint{point(extent, 0), clock + 2 * dt}};
                                const std::array compact{raw.front(), raw.back()};
                                const std::span<const NavigationTimedPoint> moving =
                                    split ? std::span<const NavigationTimedPoint>(raw)
                                          : std::span<const NavigationTimedPoint>(compact);
                                NavigationReservations table;
                                require(table.advance(1, clock) == ReservationStatus::success,
                                        "contact generation");
                                require(table.reserve(1, 1, radius / 2, moving).status
                                            == ReservationStatus::success,
                                        "contact source admitted");
                                // Exact binary32 coordinate of the original refused tangent.
                                const float x = 0x1.5fa9a6p+1F * (extent / 7);
                                for (float y :
                                     {std::nextafter(radius, 0.F),
                                      radius,
                                      std::nextafter(radius,
                                                     std::numeric_limits<float>::infinity())}) {
                                    const auto center = point(x, y);
                                    const std::array obstacle{
                                        NavigationTimedPoint{center, clock},
                                        NavigationTimedPoint{center, clock + 2 * dt}};
                                    const auto expected = y <= radius ? ReservationStatus::conflict
                                                                      : ReservationStatus::success;
                                    require(table.check(1, 2, radius / 2, obstacle).status
                                                == expected,
                                            "closed tangent/interior/one-ULP clearance must not "
                                            "depend on segmentation");
                                }
                            }
}
void stationarySpatialContacts() {
    // Stationary guidance permits touching; reservation occupancy does not.
    // Both adapters must agree on the shared mathematical sign, including tiny
    // radii for which an approximate squared distance loses a tangency.
    const motion_detail::StationarySphereCenter from{-7, 0, 0}, to{7, 0, 0};
    for (float radius : {.3F, 1.e-8F, 1.e-15F})
        for (float gap : {std::nextafter(radius, 0.F),
                          radius,
                          std::nextafter(radius, std::numeric_limits<float>::infinity())}) {
            const motion_detail::StationarySpherePair pair{
                from,
                to,
                {static_cast<double>(0x1.5fa9a6p+1F), static_cast<double>(gap), 0},
                static_cast<double>(radius)};
            require(pair.narrowSeparated() == (gap >= radius),
                    "stationary guidance preserves its open-interior boundary policy");
        }
}
void mixedRadiusContacts() {
    const float tiny = 0x1p-60F;
    for (bool reverse : {false, true})
        for (int factor : {0, 1, 2}) {
            NavigationReservations table;
            require(table.advance(1, 0) == ReservationStatus::success, "mixed radius clock");
            const std::array a{NavigationTimedPoint{{1, 0, 0}, 0},
                               NavigationTimedPoint{{1, 0, 0}, 1}};
            const std::array b{NavigationTimedPoint{{-static_cast<float>(factor) * tiny, 0, 0}, 0},
                               NavigationTimedPoint{{-static_cast<float>(factor) * tiny, 0, 0}, 1}};
            require(table.reserve(1, 1, reverse ? tiny : 1, reverse ? b : a).status
                        == ReservationStatus::success,
                    "mixed radius source");
            const auto expected =
                factor < 2 ? ReservationStatus::conflict : ReservationStatus::success;
            require(table.check(1, 2, reverse ? 1 : tiny, reverse ? a : b).status == expected,
                    "small body radius must survive a rounded binary64 sum");
        }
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
void throwingPriorityCase(float scale, std::size_t throwAt, bool admissionException) {
    NavigationReservations table;
    require(table.advance(1, 0) == ReservationStatus::success, "throwing priority clock");
    std::array<std::vector<NavigationTimedPoint>, 2> paths;
    for (std::size_t i = 0; i < paths.size(); ++i) {
        const float y = static_cast<float>(i) * 4 * scale;
        paths[i] = {{{-2 * scale, y, 0}, 0}, {{2 * scale, y, 0}, 1}, {{2 * scale, y, 0}, 2}};
        const std::array initial{paths[i].front(),
                                 NavigationTimedPoint{paths[i].front().position, 2}};
        require(table.reserve(1, i + 1, .2F * scale, initial).status == ReservationStatus::success,
                "initial owner hold");
    }
    const auto original = paths;
    const std::array requests{
        coordination_detail::MutableReservationRequest{1, .2F * scale, &paths[0]},
        coordination_detail::MutableReservationRequest{2, .2F * scale, &paths[1]}};
    std::size_t polls{};
    bool caught{};
    try {
        static_cast<void>(coordination_detail::ReservationBatchScheduler::schedule(
            table, 1, requests, .03125, 32, 2, [&] {
                if (++polls == throwAt) {
                    if (admissionException)
                        throw foundation_detail::MemoryBudgetExceeded{};
                    throw 37;
                }
                return true;
            }));
    } catch (const foundation_detail::MemoryBudgetExceeded&) {
        caught = admissionException;
    } catch (int value) {
        caught = !admissionException && value == 37;
    }
    require(caught && polls == throwAt, "foreign callback exceptions propagate unchanged");
    require(table.info().agents == 2 && table.info().points == 4,
            "callback exception never publishes a table prefix");
    for (std::size_t i = 0; i < paths.size(); ++i) {
        require(table.sample(1, i + 1, 1).position == original[i].front().position,
                "live owners retain their initial holds");
        require(paths[i].size() == original[i].size(), "caller path shape preserved");
        for (std::size_t j = 0; j < paths[i].size(); ++j)
            require(paths[i][j].position == original[i][j].position
                        && paths[i][j].seconds == original[i][j].seconds,
                    "caller output remains unchanged after callback exception");
    }
}
void throwingPriorityPublication() {
    for (float scale : {.5F, 1.F, 4.F})
        for (std::size_t throwAt : {1U, 2U, 3U})
            for (bool admissionException : {false, true})
                throwingPriorityCase(scale, throwAt, admissionException);
    std::cout << "priority_callback_exception_variants=18\n";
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
    RgnReservationSettings settings = RGN_RESERVATION_SETTINGS_INIT;
    settings.maximum_agents = 2;
    settings.maximum_points = 4;
    RgnReservations* table{};
    require(rgn_navigation_reservations_create(&settings, &table) == RGN_NAVIGATION_SUCCESS,
            "C create");
    const std::unique_ptr<RgnReservations, decltype(&rgn_navigation_reservations_destroy)> owner{
        table, &rgn_navigation_reservations_destroy};
    std::uint32_t status{};
    require(rgn_navigation_reservations_advance(table, 1, 0, &status) == RGN_NAVIGATION_SUCCESS
                && status == RGN_RESERVATION_SUCCESS,
            "C clock");
    const std::array left{RgnTimedPoint{{-2, 0, 0}, 0, 0}, RgnTimedPoint{{-2, 0, 0}, 0, 4}};
    const std::array right{RgnTimedPoint{{2, 0, 0}, 0, 0}, RgnTimedPoint{{2, 0, 0}, 0, 4}};
    const std::array requests{RgnReservationRequest{1, .2F, 0, left.data(), 2},
                              RgnReservationRequest{2, .2F, 0, right.data(), 2}};
    RgnReservationConflict conflict = RGN_RESERVATION_CONFLICT_INIT;
    require(rgn_navigation_reservations_reserve_all(table, 1, requests.data(), 2, &conflict)
                    == RGN_NAVIGATION_SUCCESS
                && conflict.status == RGN_RESERVATION_SUCCESS,
            "C group accepted");
    RgnReservationSample sample = RGN_RESERVATION_SAMPLE_INIT;
    require(rgn_navigation_reservations_sample(table, 1, 1, 2, &sample) == RGN_NAVIGATION_SUCCESS
                && sample.status == RGN_RESERVATION_SUCCESS && sample.position.x == -2
                && sample.radius == .2F && sample.next_seconds == 4,
            "C sample");
    require(rgn_navigation_reservations_check_step(table, 1, 1, .2F, &left[0], &left[1], &conflict)
                    == RGN_NAVIGATION_SUCCESS
                && conflict.status == RGN_RESERVATION_SUCCESS,
            "C tracking");
    require(rgn_navigation_reservations_check_step(table, 1, 1, .2F, &left[0], &right[1], &conflict)
                    == RGN_NAVIGATION_SUCCESS
                && conflict.status == RGN_RESERVATION_CONFLICT,
            "C deviation");
    auto oversized = requests;
    oversized[1].point_count = 1000000;
    require(rgn_navigation_reservations_reserve_all(table, 1, oversized.data(), 2, &conflict)
                    == RGN_NAVIGATION_SUCCESS
                && conflict.status == RGN_RESERVATION_BUDGET_EXCEEDED,
            "C point quota precedes payload access");
    require(rgn_navigation_reservations_reserve_all(table, 2, oversized.data(), 2, &conflict)
                    == RGN_NAVIGATION_SUCCESS
                && conflict.status == RGN_RESERVATION_STALE,
            "stale group precedence");
}
void brakingAbiPrefixes() {
    RgnNavigationEngineCreateInfo creation = RGN_NAVIGATION_ENGINE_CREATE_INFO_INIT;
    RgnNavigationEngine* engine{};
    require(rgn_navigation_engine_create(&creation, &engine) == RGN_NAVIGATION_SUCCESS,
            "prefix engine");
    const std::unique_ptr<RgnNavigationEngine, decltype(&rgn_navigation_engine_destroy)>
        engineOwner{engine, &rgn_navigation_engine_destroy};
    RgnReservationSettings limits = RGN_RESERVATION_SETTINGS_INIT;
    RgnReservations* table{};
    require(rgn_navigation_reservations_create(&limits, &table) == RGN_NAVIGATION_SUCCESS,
            "prefix table");
    const std::unique_ptr<RgnReservations, decltype(&rgn_navigation_reservations_destroy)>
        tableOwner{table, &rgn_navigation_reservations_destroy};
    RgnReservationRecoveryObservation observation{};
    observation.observed = RGN_MOVEMENT_STATE_INIT;
    RgnReservationRecoverySettings recovery = RGN_RESERVATION_RECOVERY_SETTINGS_INIT;
    recovery.maximum_points = 2;
    std::array<RgnTimedPoint, 2> points{};
    RgnReservationRecoverySchedule schedule{};
    RgnReservationRecoveryInfo info = RGN_RESERVATION_RECOVERY_INFO_INIT;
    const auto recover = [&] {
        return rgn_navigation_engine_recover_reservations(engine,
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
    recovery.struct_size = offsetof(RgnReservationRecoverySettings, braking);
    recovery.braking = recovery.reserved3 = 99;
    require(recover() == RGN_NAVIGATION_SUCCESS && info.path_status == RGN_PATH_INVALID_REQUEST,
            "old recovery prefix ignores unavailable extension and reaches handle validation");
    recovery.struct_size += 4;
    require(recover() == RGN_NAVIGATION_INVALID_ARGUMENT, "partial recovery extension refused");
    recovery.struct_size = sizeof(recovery);
    require(recover() == RGN_NAVIGATION_INVALID_ARGUMENT, "unknown recovery flags refused");
    recovery.braking = 1;
    recovery.reserved3 = 0;
    require(recover() == RGN_NAVIGATION_SUCCESS, "full braking recovery extension accepted");
    recovery.struct_size = offsetof(RgnReservationRecoverySettings, delay_departure);
    recovery.delay_departure = recovery.reserved4 = 99;
    require(recover() == RGN_NAVIGATION_SUCCESS, "ABI 1.82 ignores the absent delay extension");
    recovery.struct_size += 4;
    require(recover() == RGN_NAVIGATION_INVALID_ARGUMENT, "partial delay extension refused");
    recovery.struct_size = sizeof(recovery);
    require(recover() == RGN_NAVIGATION_INVALID_ARGUMENT, "unknown delay flags refused");
    recovery.delay_departure = 1;
    recovery.reserved4 = 0;
    require(recover() == RGN_NAVIGATION_SUCCESS, "full departure delay extension accepted");
    recovery.struct_size = offsetof(RgnReservationRecoverySettings, maximum_priority_orders);
    recovery.maximum_priority_orders = 0;
    require(recover() == RGN_NAVIGATION_SUCCESS, "ABI 1.84 ignores absent order quota");
    recovery.struct_size += 4;
    require(recover() == RGN_NAVIGATION_INVALID_ARGUMENT, "partial order extension refused");
    recovery.struct_size = sizeof(recovery);
    require(recover() == RGN_NAVIGATION_INVALID_ARGUMENT, "zero order quota refused");
    recovery.maximum_priority_orders = 2;
    require(recover() == RGN_NAVIGATION_SUCCESS, "full priority extension accepted");
    RgnTrafficSettings traffic = RGN_TRAFFIC_SETTINGS_INIT;
    RgnTrafficInfo decision = RGN_TRAFFIC_INFO_INIT;
    RgnReservationRecoveryInfo candidateInfo = RGN_RESERVATION_RECOVERY_INFO_INIT;
    RgnReservationRecoverySchedule candidateSchedule{};
    std::array<RgnTimedPoint, 2> candidatePoints{};
    RgnReservationRecoveryBuffer current = RGN_RESERVATION_RECOVERY_BUFFER_INIT;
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
        return rgn_navigation_engine_reconsider_reservations(
            engine, table, &observation, 1, &traffic, &recovery, &current, &candidate, &decision);
    };
    info.failed_agent = candidateInfo.failed_agent = 919;
    for (auto* buffer : {&current, &candidate}) {
        buffer->point_capacity = 1;
        require(compare() == RGN_NAVIGATION_BUDGET_EXCEEDED && info.failed_agent == 919
                    && candidateInfo.failed_agent == 919,
                "both traffic capacities checked before mutation or any output write");
        buffer->point_capacity = 2;
        buffer->struct_size = 8;
        require(compare() == RGN_NAVIGATION_INVALID_ARGUMENT,
                "partial traffic output descriptor refused");
        buffer->struct_size = sizeof(*buffer);
    }
    require(compare() == RGN_NAVIGATION_SUCCESS && decision.decision == RGN_TRAFFIC_FAILED
                && decision.status == RGN_PATH_INVALID_REQUEST,
            "traffic transport returns typed engine refusal");
    RgnFormationSettings formation = RGN_FORMATION_SETTINGS_INIT;
    RgnFormationInfo placement = RGN_FORMATION_INFO_INIT;
    RgnFormationAssignment assignment{};
    assignment.agent = 919;
    RgnPluginTransform frame{{0, 0, 0}, {1, 0, 0}, {0, 0, 1}};
    const auto form = [&](uint64_t capacity) {
        return rgn_navigation_engine_navigate_formation(engine,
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
    require(form(0) == RGN_NAVIGATION_BUDGET_EXCEEDED && assignment.agent == 919,
            "formation capacity admitted before handle resolution or output writes");
    require(form(1) == RGN_NAVIGATION_SUCCESS && placement.status == RGN_PATH_INVALID_REQUEST
                && info.path_status == RGN_PATH_INVALID_REQUEST && assignment.agent == 919,
            "formation transport returns typed failure without partial assignments");
    RgnMotionScheduleSettings preview = RGN_MOTION_SCHEDULE_SETTINGS_INIT;
    RgnMovementState terminal = RGN_MOVEMENT_STATE_INIT;
    std::uint64_t count{}, steps{};
    std::uint32_t status{};
    const auto predict = [&] {
        return rgn_navigation_engine_reservation_trajectory(engine,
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
    preview.struct_size = offsetof(RgnMotionScheduleSettings, braking);
    preview.braking = preview.reserved3 = 99;
    require(predict() == RGN_NAVIGATION_SUCCESS && status == RGN_PATH_INVALID_REQUEST,
            "old preview prefix remains readable");
    preview.struct_size += 4;
    require(predict() == RGN_NAVIGATION_INVALID_ARGUMENT, "partial preview extension refused");
    preview.struct_size = sizeof(preview);
    require(predict() == RGN_NAVIGATION_INVALID_ARGUMENT, "unknown preview flags refused");
    preview.braking = 1;
    preview.reserved3 = 0;
    require(predict() == RGN_NAVIGATION_SUCCESS, "full braking preview extension accepted");
}
} // namespace
int main() {
    try {
        closedSpatialContacts();
        stationarySpatialContacts();
        mixedRadiusContacts();
        nativeBatch();
        cancelledPriorityPublication();
        throwingPriorityPublication();
        executionContracts();
        abiBatch();
        brakingAbiPrefixes();
        std::cout << "Atomic reservation group contracts passed\n";
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
