#include <beyond_the_stars/native_api.h>
#include <beyond_the_stars/planning/coordination/navigation_reservations.h>

#include <array>
#include <cstdint>
#include <exception>
#include <iostream>
#include <limits>
#include <memory>
#include <stdexcept>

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
} // namespace
int main() {
    try {
        nativeBatch();
        executionContracts();
        abiBatch();
        std::cout << "Atomic reservation group contracts passed\n";
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
