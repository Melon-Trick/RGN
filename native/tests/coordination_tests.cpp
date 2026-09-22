#include <beyond_the_stars/native_api.h>
#include <beyond_the_stars/navigation/navigation.h>
#include <beyond_the_stars/planning/coordination/navigation_congestion.h>
#include <beyond_the_stars/planning/coordination/navigation_reservations.h>
#include <beyond_the_stars/planning/core/navigation_query_policy.h>
#include <beyond_the_stars/world/geometry/trajectory_constraint.h>

#include <array>
#include <atomic>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <fstream>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <thread>

using namespace beyond_the_stars;
namespace {
void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
void reservations() {
    for (const float scale : {.01F, 1.F, 100.F}) {
        NavigationReservations table(NavigationReservationSettings{}.agents(4).points(12));
        require(table.advance(1, 0) == ReservationStatus::success,
                "initialize temporal generation");
        const std::array a{NavigationTimedPoint{{-scale, 0, 0}, 0},
                           NavigationTimedPoint{{scale, 0, 0}, 2}};
        const std::array b{a.back(), a.front()};
        const std::array crossing{NavigationTimedPoint{{0, -scale, 0}, 0},
                                  NavigationTimedPoint{{0, scale, 0}, 2}};
        require(table.reserve(1, 1, .1F * scale, a).status == ReservationStatus::success,
                "first reservation");
        const auto hit = table.check(1, 2, .1F * scale, crossing);
        require(hit.status == ReservationStatus::conflict && hit.otherAgent == 1 && hit.seconds > .8
                    && hit.seconds < 1,
                "crossing diagonals must collide BETWEEN temporal vertices");
        require(table.reserve(1, 2, 0, b).status == ReservationStatus::invalidRequest,
                "reversed timestamps invalid");
        const std::array swap{NavigationTimedPoint{{scale, 0, 0}, 0},
                              NavigationTimedPoint{{-scale, 0, 0}, 2}};
        require(table.reserve(1, 2, 0, swap).status == ReservationStatus::conflict,
                "head-on edge swap");
        const std::array elevated{NavigationTimedPoint{{0, -scale, scale}, 0},
                                  NavigationTimedPoint{{0, scale, scale}, 2}};
        require(table.reserve(1, 2, .1F * scale, elevated).status == ReservationStatus::success,
                "3D overpass");
        require(table.reserve(1, 2, .1F * scale, crossing).status == ReservationStatus::conflict
                    && table.info().agents == 2 && table.info().points == 4,
                "rejected replacement preserves old booking");
        require(table.check(1, 3, .1F * scale, elevated).status == ReservationStatus::conflict,
                "old booking remains occupied after refused replacement");
        const std::array wait{NavigationTimedPoint{{0, 0, 0}, .5},
                              NavigationTimedPoint{{0, 0, 0}, 1.5}};
        require(table.check(1, 3, .1F * scale, wait).status == ReservationStatus::conflict,
                "waiting occupancy");
        require(table.advance(2, 1) == ReservationStatus::success && table.info().agents == 0,
                "world mutation invalidates all bookings");
        require(table.check(1, 1, 0, a).status == ReservationStatus::stale
                    && table.release(1, 1) == ReservationStatus::stale,
                "stale booking must not report free admission");
        require(table.advance(1, 1) == ReservationStatus::stale
                    && table.advance(2, .5) == ReservationStatus::invalidRequest,
                "clock and revision cannot go backwards");
        const std::array later{NavigationTimedPoint{{0, 0, 0}, 1},
                               NavigationTimedPoint{{0, 0, 0}, 3}};
        require(table.reserve(2, 1, 0, later).status == ReservationStatus::success,
                "new generation admission");
        require(table.advance(2, 3) == ReservationStatus::success && table.info().points == 0,
                "expiry releases budget");
    }
    NavigationReservations table(NavigationReservationSettings{}.agents(8).points(16));
    require(table.advance(1, 0) == ReservationStatus::success, "concurrent setup");
    const std::array path{NavigationTimedPoint{{0, 0, 0}, 0}, NavigationTimedPoint{{1, 0, 0}, 1}};
    std::atomic_uint successes{};
    std::array<std::thread, 8> threads;
    for (std::size_t i = 0; i < threads.size(); ++i)
        threads[i] = std::thread([&, i] {
            if (table.reserve(1, i + 1, .5F, path).status == ReservationStatus::success)
                ++successes;
        });
    for (auto& thread : threads)
        thread.join();
    require(successes == 1 && table.info().agents == 1, "atomic concurrent admission");
}
void congestion() {
    NavigationCongestion traffic(
        NavigationCongestionSettings{}.capacity(1).blend(.5F).hysteresis(.1F));
    const TrajectoryConstraintStamp stamp{navigation_domains::volume, 7, 3};
    require(!traffic.capture() && traffic.advance(stamp, 0), "initialize congestion");
    const Aabb box{{-1, -1, -1}, {1, 1, 1}};
    require(traffic.observe(1, box, 4) && !traffic.observe(2, box, 4),
            "bounded observation admission");
    QueryPolicyContext context;
    context.domain = stamp.domain;
    context.source = stamp.source;
    context.revision = stamp.revision;
    context.from = {-2, 0, 0};
    context.to = {2, 0, 0};
    context.operation = QueryPolicyOperation::traversalCost;
    context.defaultValue = 4;
    const auto first = traffic.capture();
    require(std::abs(first->evaluate(context) - 12) < .0001F, "integrated segment pressure");
    require(traffic.observe(1, box, 4.05F), "refresh in deadband");
    require(std::abs(traffic.capture()->evaluate(context) - 12) < .0001F,
            "hysteresis avoids jitter");
    require(traffic.advance(stamp, 2), "decay clock");
    require(std::abs(traffic.capture()->evaluate(context) - 8) < .0001F
                && first->evaluate(context) == 12,
            "half-life and immutable retained policy");
    auto base = std::make_shared<NavigationQueryCallbacks>();
    base->filter([](const auto&) { return false; });
    auto composed = traffic.capture(base);
    context.operation = QueryPolicyOperation::filter;
    require(composed->evaluate(context) == 0, "preserve composed filter");
    context.operation = QueryPolicyOperation::traversalCost;
    ++context.revision;
    require(!std::isfinite(first->evaluate(context)), "stale provider cost must fail");
    --context.revision;
    require(!traffic.advance({stamp.domain, stamp.source, stamp.revision - 1}, 2),
            "reject old world revision");
    require(traffic.advance(stamp, 10) && traffic.observations().empty()
                && traffic.capture()->evaluate(context) == 4,
            "expiry restores ordinary cost");
    NavigationCongestion world(NavigationCongestionSettings{}.appliesTo(CongestionScope::world));
    require(world.advance(stamp, 0) && world.observe(1, box, 4), "world congestion setup");
    const auto snapshot = world.capture();
    context.source = stamp.source + 100;
    context.domain = navigation_domains::ground;
    require(snapshot->evaluate(context) == 12, "world scope spans provider-local identities");
    require(world.advance({stamp.domain, stamp.source, stamp.revision + 1}, 1)
                && !std::isfinite(snapshot->evaluate(context)),
            "world mutation invalidates all retained global policies");
}
void schedules(const char* evidence) {
    NavigationReservations table(
        NavigationReservationSettings{}.agents(8).points(32).delayStep(.05).delaySteps(80));
    require(table.advance(1, 0) == ReservationStatus::success, "schedule initialization");
    const std::array a{NavigationTimedPoint{{-2, 0, 0}, 0},
                       NavigationTimedPoint{{2, 0, 0}, 4},
                       NavigationTimedPoint{{2, 0, 0}, 6}};
    const std::array b{NavigationTimedPoint{{0, -2, 0}, 0},
                       NavigationTimedPoint{{0, 2, 0}, 4},
                       NavigationTimedPoint{{0, 2, 0}, 6}};
    const auto first = table.schedule(1, 1, .25F, a);
    const auto second = table.schedule(1, 2, .25F, b);
    require(first.conflict.status == ReservationStatus::success && first.delaySeconds == 0,
            "first schedule has no artificial waiting");
    require(second.conflict.status == ReservationStatus::success && second.delaySeconds > 0
                && second.points.size() == 4
                && second.points[0].position == second.points[1].position,
            "crossing departure delayed with explicit stationary occupancy");
    require(table.check(1, 2, .25F, second.points).status == ReservationStatus::success,
            "accepted shifted schedule still conflict-free");
    // Independent dense-time oracle verifies output, rather than reusing the collision routine.
    auto sample = [](const auto& points, double time) {
        for (std::size_t i = 1; i < points.size(); ++i) {
            if (time <= points[i].seconds) {
                const auto t = static_cast<float>((time - points[i - 1].seconds)
                                                  / (points[i].seconds - points[i - 1].seconds));
                return points[i - 1].position + (points[i].position - points[i - 1].position) * t;
            }
        }
        return points.back().position;
    };
    std::ofstream csv;
    if (evidence) {
        csv.open(evidence);
        require(csv.good(), "open reservation evidence");
        csv << "seconds,ax,ay,bx,by,separation,delay\n";
    }
    for (unsigned tick = 0; tick <= 6000; ++tick) {
        const double time = static_cast<double>(tick) / 1000;
        const Vec3 p = sample(first.points, time), q = sample(second.points, time);
        const float separation = distance(p, q);
        require(separation > .5F, "independent swept-body sample collision");
        if (csv && tick % 20 == 0)
            csv << time << ',' << p.x << ',' << p.y << ',' << q.x << ',' << q.y << ',' << separation
                << ',' << second.delaySeconds << '\n';
    }
    NavigationReservations blocked(NavigationReservationSettings{}.delaySteps(10));
    require(blocked.advance(1, 0) == ReservationStatus::success, "blocked setup");
    const std::array stationary{NavigationTimedPoint{{0, -2, 0}, 0},
                                NavigationTimedPoint{{0, -2, 0}, 10}};
    require(blocked.reserve(1, 1, .25F, stationary).status == ReservationStatus::success,
            "blocked starting position");
    const auto exhausted = blocked.schedule(1, 2, .25F, b);
    require(exhausted.conflict.status == ReservationStatus::budgetExceeded
                && exhausted.points.empty() && exhausted.attempts == 11
                && blocked.info().agents == 1,
            "cannot teleport away the starting wait to hide a collision");
}
void ffi() {
    BtsNativeApi api = BTS_NATIVE_API_INIT;
    require(bts_native_get_api(BTS_NATIVE_ABI_VERSION_MAJOR, &api) == BTS_NAVIGATION_SUCCESS,
            "dispatch");
    BtsReservationSettings settings = BTS_RESERVATION_SETTINGS_INIT;
    settings.maximum_points = 2;
    BtsReservations* table{};
    require(api.reservations_create(&settings, &table) == 0 && table, "C create");
    uint32_t status{};
    require(api.reservations_advance(table, 1, 0, &status) == 0
                && status == BTS_RESERVATION_SUCCESS,
            "C clock");
    const BtsTimedPoint points[]{{{0, 0, 0}, 0, 0}, {{1, 0, 0}, 0, 1}};
    BtsReservationConflict output = BTS_RESERVATION_CONFLICT_INIT;
    require(api.reservations_reserve(table, 1, 1, .5F, points, 2, &output) == 0
                && output.status == BTS_RESERVATION_SUCCESS,
            "C reserve");
    require(api.reservations_check(table, 1, 2, .5F, points, 1000000, &output) == 0
                && output.status == BTS_RESERVATION_BUDGET_EXCEEDED,
            "C refuses oversized buffer before conversion or dereference");
    require(api.reservations_release(table, 1, 1, &status) == 0 && status == 0, "C release");
    api.reservations_destroy(table);
}
} // namespace
int main(int argc, char** argv) {
    try {
        reservations();
        congestion();
        schedules(argc > 1 ? argv[1] : nullptr);
        ffi();
        std::cout << "Coordination contracts passed\n";
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
