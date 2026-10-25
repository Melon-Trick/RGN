#include "reservation_wait_geometry_tests.h"

#include <rgn/motion/agent/agent_profile.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/navigation_motion_schedule.h>
#include <rgn/motion/control/navigation_reservation_execution.h>
#include <rgn/motion/trajectory/motion_plan.h>
#include <rgn/motion/trajectory/smoothing_mode.h>
#include <rgn/navigation/foundation/navigation_domain.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/coordination/navigation_reservations.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/world/geometry/trajectory_constraint.h>

#include <array>
#include <cmath>
#include <cstddef>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <vector>

namespace {
using namespace rgn;
constexpr float step = .03125F;
constexpr std::size_t waitTicks = 4;
void require(bool condition, const char* message) {
    if (!condition)
        throw std::runtime_error(message);
}
class OpenSupport final : public TrajectoryConstraint {
public:
    TrajectoryConstraintStamp stamp() const override {
        return {navigation_domains::volume, 1, 1};
    }
    bool contains(Vec3 point) const override {
        return point.finite();
    }
    bool permitsSegment(Vec3 from, Vec3 to, float radius) const override {
        return contains(from) && contains(to) && std::isfinite(radius) && radius >= 0;
    }
};
void delayed(float scale, Vec3 direction, SmoothingMode smoothing, float cachedLength) {
    const Vec3 start = Vec3{2, -3, 1} * scale;
    const Vec3 offset = Vec3{.03125F, -.0625F, .125F} * scale;
    Path path;
    path.points = {{start}, {start + direction * (3 * scale)}};
    path.length = cachedLength;
    MotionPlanSettings planSettings;
    planSettings.smoothing.mode = smoothing;
    planSettings.fitting.agentRadius = .1F * scale;
    const auto plan =
        MotionPlan::buildConstrained(path, std::make_shared<OpenSupport>(), 0, planSettings);
    require(plan.segmentCount() == 1 && (smoothing == SmoothingMode::linear || plan.trajectory()),
            "wait fixture must retain the requested geometry representation");
    require(plan.path().length == cachedLength, "fixture must preserve inaccurate source metadata");
    NavigationAgentProfile profile;
    profile.domains = {navigation_domains::volume};
    profile.radius = .1F * scale;
    profile.maximumSpeed = 2 * scale;
    profile.maximumAcceleration = 4 * scale;
    profile.maximumDeceleration = 4 * scale;
    profile.maximumJerk = 8 * scale;
    MovementControllerSettings tracking;
    tracking.waypointTolerance = .05F * scale;
    tracking.arrivalTolerance = .05F * scale;
    tracking.lookAheadDistance = 2 * scale;
    tracking.slowdownDistance = 2 * scale;
    MovementController controller(profile, tracking);
    require(controller.setMotionPlan(plan), "wait fixture plan admitted");
    MovementState initial;
    initial.position = start;
    initial.forward = direction;
    const auto settings =
        NavigationMotionScheduleSettings{}.step(step).steps(2048).hold(.125).offset(offset);
    const auto forecast = buildMotionSchedule(controller, initial, settings);
    if (forecast.status != PathStatus::success || forecast.steps <= 1)
        std::cerr << "fixture scale=" << scale << " direction=" << direction.x << ',' << direction.y
                  << ',' << direction.z << " smoothing=" << static_cast<unsigned>(smoothing)
                  << " cache=" << cachedLength
                  << " forecast=" << static_cast<unsigned>(forecast.status)
                  << " steps=" << forecast.steps << '\n';
    require(forecast.status == PathStatus::success && forecast.steps > 1,
            "fixture must have a complete nonstationary native forecast");
    const double departure = waitTicks * static_cast<double>(step);
    std::vector<NavigationTimedPoint> points{{start + offset, 0}};
    for (const auto& point : forecast.points)
        points.push_back({point.position, departure + point.seconds});
    auto table = std::make_shared<NavigationReservations>();
    require(table->advance(1, 0) == ReservationStatus::success, "wait fixture clock");
    require(table->reserve(1, 1, profile.radius, points).status == ReservationStatus::success,
            "exact-radius delayed forecast publication");
    const auto binding =
        NavigationReservationExecution{}.source(table).owner(1, 1).body(profile.radius, offset);
    for (std::size_t tick = 0; tick < waitTicks; ++tick) {
        require(table->advance(1, static_cast<double>(tick) * static_cast<double>(step))
                    == ReservationStatus::success,
                "wait clock advances");
        const auto command = executeReservedMovement(controller, binding, initial, step);
        require(command.reservation.status == ReservationStatus::success && command.movement.valid
                    && command.waiting && !command.movement.reachedPathEnd
                    && command.movement.desiredVelocity == Vec3{}
                    && command.movement.desiredAcceleration == Vec3{},
                "nonzero retained geometry waits even when cached Path::length is zero");
    }
    const auto afterWait = buildMotionSchedule(controller, initial, settings);
    require(afterWait.status == forecast.status && afterWait.steps == forecast.steps
                && afterWait.points.size() == forecast.points.size(),
            "wait preserves all follower/progress state");
    for (std::size_t i = 0; i < forecast.points.size(); ++i)
        require(afterWait.points[i].position == forecast.points[i].position
                    && afterWait.points[i].seconds == forecast.points[i].seconds,
                "continuation after wait is bit-identical to the original forecast");
    auto reference = snapshotMotionController(controller);
    require(reference.has_value(), "independent ordinary controller snapshot");
    auto observed = initial;
    for (std::size_t tick = 0; tick < forecast.steps; ++tick) {
        require(table->advance(1, departure + static_cast<double>(tick) * static_cast<double>(step))
                    == ReservationStatus::success,
                "moving clock advances");
        const auto expected = reference->update(observed, step);
        const auto actual = executeReservedMovement(controller, binding, observed, step);
        require(actual.reservation.status == ReservationStatus::success && actual.movement.valid
                    && actual.movement.desiredVelocity == expected.desiredVelocity
                    && actual.movement.desiredAcceleration == expected.desiredAcceleration
                    && actual.movement.desiredJerk == expected.desiredJerk,
                "departure preserves ordinary derivatives without an additional tracking margin");
        observed.position += actual.movement.desiredVelocity * step;
        observed.velocity = actual.movement.desiredVelocity;
        observed.acceleration = actual.movement.desiredAcceleration;
        observed.forward = actual.movement.desiredForward;
        observed.up = actual.movement.desiredUp;
        if (tick + 1 == forecast.steps)
            require(actual.movement.reachedPathEnd && observed.velocity == Vec3{}
                        && observed.acceleration == Vec3{},
                    "native arrival requires complete braking");
    }
}
} // namespace
void reservationWaitGeometryTests() {
    constexpr std::array directions{Vec3{1, 0, 0}, Vec3{0, 1, 0}, Vec3{0, 0, 1}};
    std::size_t variants{};
    for (const float scale : {.5F, 1.F, 4.F})
        for (const auto axis : directions)
            for (const float sign : {-1.F, 1.F})
                for (const auto mode : {SmoothingMode::linear, SmoothingMode::cubicHermite})
                    for (const float cache : {0.F, 1024.F}) {
                        delayed(scale, axis * sign, mode, cache);
                        ++variants;
                    }
    std::cout << "reservation_wait_geometry_variants=" << variants << '\n';
}
