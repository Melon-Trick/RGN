#pragma once

#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/motion/agent/agent_profile.h>
#include <rgn/motion/control/guidance/preparation_support.h>
#include <rgn/motion/control/guidance/serial_preparation.h>
#include <rgn/motion/control/guidance/stationary_controller.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/movement_prediction_mode.h>
#include <rgn/motion/control/movement_preparation.h>
#include <rgn/motion/control/navigation_motion_schedule.h>
#include <rgn/motion/control/navigation_stationary_ground.h>
#include <rgn/motion/control/preparation/entry.h>
#include <rgn/motion/trajectory/smoothing_mode.h>
#include <rgn/navigation/foundation/navigation_domain.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/coordination/navigation_reservations.h>
#include <rgn/planning/coordination/serial_cohort.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/core/query_options.h>
#include <rgn/planning/incremental/navigation_incremental_routes.h>
#include <rgn/world/geometry/trajectory_constraint.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <functional>
#include <iostream>
#include <limits>
#include <memory>
#include <span>
#include <stdexcept>
#include <string_view>
#include <utility>
#include <vector>

namespace rgn_test::stationary_cohort {
using namespace rgn;
using namespace rgn::guidance_detail;
inline void require(bool condition, const char* message) {
    if (!condition)
        throw std::runtime_error(message);
}
class Plane final : public TrajectoryConstraint {
public:
    std::function<void()> onStamp;
    std::function<void()> onPermit;
    std::function<void(float)> onRadius;
    std::uint64_t revision{1};
    TrajectoryConstraintStamp stamp() const override {
        if (onStamp)
            onStamp();
        return {navigation_domains::ground, 1, revision};
    }
    bool contains(Vec3 point) const override {
        return point.finite();
    }
    bool permitsSegment(Vec3 from, Vec3 to, float radius) const override {
        if (onRadius)
            onRadius(radius);
        if (onPermit)
            onPermit();
        return from.finite() && to.finite() && radius >= 0;
    }
};
inline Vec3 transform(Vec3 position, float scale, unsigned turn, Vec3 offset) {
    for (unsigned i = 0; i < turn; ++i)
        position = {-position.y, position.x, position.z};
    return position * scale + offset;
}
struct Fixture {
    std::shared_ptr<RetainedMemoryBudget> budget{std::make_shared<RetainedMemoryBudget>(2097152)};
    std::shared_ptr<Plane> terrain{std::make_shared<Plane>()};
    std::shared_ptr<StationaryBodies> fixed{std::make_shared<StationaryBodies>()};
    NavigationAgentProfile agent;
    QueryControl control;
    std::array<QueryControl, 2> actorControls;
    std::array<MovementPredictionMode, 2> modes{MovementPredictionMode::tracking,
                                                MovementPredictionMode::brakingPrefix};
    NavigationMotionScheduleSettings forecast;
    std::vector<StationaryCohortMember> members;
    float margin;
    Fixture(float scale = 1, unsigned turn = 0, Vec3 offset = {}, bool reverse = false)
        : margin(.025F * scale) {
        control.memoryBudget = budget;
        for (auto& actor : actorControls)
            actor.memoryBudget = budget;
        agent.radius = .125F * scale;
        agent.height = .25F * scale;
        agent.maximumSpeed = 2 * scale;
        agent.maximumAcceleration = agent.maximumDeceleration = 8 * scale;
        agent.maximumJerk = 64 * scale;
        forecast.step(1.F / 30).steps(4096).hold(0);
        MovementControllerSettings controller;
        controller.motionPlan.smoothing.mode = SmoothingMode::linear;
        controller.waypointTolerance = .1F * scale;
        controller.lookAheadDistance = .5F * scale;
        controller.slowdownDistance = scale;
        controller.arrivalRadius(.2F * scale);
        NavigationIncrementalSettings routing;
        routing.memoryBudget = budget;
        for (unsigned i = 0; i < 2; ++i) {
            const auto slot = reverse ? 1 - i : i;
            const auto start = transform({slot ? 4.F : -4.F, -2, 0}, scale, turn, offset);
            const auto target = transform({slot ? -4.F : 4.F, 2, 0}, scale, turn, offset);
            members.push_back({{terrain,
                                fixed,
                                {start, {}, {}, {}, agent.radius},
                                target,
                                agent.radius,
                                .1F * scale,
                                controller,
                                routing,
                                StationaryVisibilityPolicy::materialized,
                                16,
                                100000,
                                actorControls[i],
                                control,
                                budget},
                               agent,
                               MovementState{start},
                               modes});
        }
    }
};
// Real native continuous reservation oracle, with initial waits and all terminal
// occupations extended to the SAME horizon. This test adapter owns its table;
// there is no live publication and no endpoint-only collision approximation.
class Certificate final : public StationaryCohortCertificate {
public:
    const Fixture& fixture;
    std::size_t calls{}, reject{};
    PathStatus source{PathStatus::success};
    bool throws{};
    std::function<void()> onCertificate;
    explicit Certificate(const Fixture& value) : fixture(value) {}
    PathStatus sourceStatus() const override {
        return source;
    }
    PathStatus certify(std::span<const PreparedMovementController> candidates,
                       std::span<const std::size_t>) override {
        ++calls;
        if (onCertificate)
            onCertificate();
        if (throws)
            throw std::runtime_error("foreign certificate");
        if (calls <= reject)
            return PathStatus::noPath;
        double horizon{};
        for (const auto& candidate : candidates) {
            if (!candidate || candidate.pointCount() < 2)
                return PathStatus::invalidRequest;
            horizon = std::max(horizon, candidate.point(candidate.pointCount() - 1)->seconds);
        }
        NavigationReservationSettings settings;
        settings.agents(16).points(16384);
        NavigationReservations table(settings);
        require(table.advance(1, 0) == ReservationStatus::success, "fresh oracle epoch");
        for (std::size_t i = 0; i < fixture.fixed->size(); ++i) {
            const auto& fixed = (*fixture.fixed)[i];
            const auto center = fixed.position + fixed.centerOffset;
            const std::array points{NavigationTimedPoint{center, 0},
                                    NavigationTimedPoint{center, horizon}};
            // Fixed observations are exact immobile occupations. Tracking error
            // belongs to moving controllers, whose tubes retain that allowance.
            const auto result = table.reserve(1, candidates.size() + i + 1, fixed.radius, points);
            if (result.status == ReservationStatus::conflict)
                return PathStatus::noPath;
            require(result.status == ReservationStatus::success, "fixed full-horizon occupancy");
        }
        for (std::size_t i = 0; i < candidates.size(); ++i) {
            const auto& candidate = candidates[i];
            std::vector<NavigationTimedPoint> points;
            if (candidate.point(0)->seconds > 0)
                points.push_back({candidate.point(0)->position, 0});
            for (std::size_t p = 0; p < candidate.pointCount(); ++p)
                points.push_back(*candidate.point(p));
            if (points.back().seconds < horizon)
                points.push_back({points.back().position, horizon});
            const auto result = table.reserve(
                1, i + 1, fixture.members[i].request.mover.radius + fixture.margin, points);
            if (result.status == ReservationStatus::conflict)
                return PathStatus::noPath;
            require(result.status == ReservationStatus::success, "well-formed complete occupancy");
        }
        return PathStatus::success;
    }
};
inline void independentConflict(Fixture& fixture, Certificate& certificate) {
    std::vector<PreparedMovementController> candidates;
    for (const auto& member : fixture.members) {
        StationaryControllerStaging staging;
        require(prepareStationaryController(member.request, member.agent, staging)
                    == PathStatus::success,
                "independent spatial proposal succeeds");
        staging.support->beginExecution();
        candidates.push_back(prepareMovementController(*staging.controller,
                                                       member.initial,
                                                       member.modes,
                                                       fixture.forecast,
                                                       staging.support->execution()));
    }
    require(certificate.certify(candidates, {}) == PathStatus::noPath,
            "independently successful forecasts intersect");
    certificate.calls = 0;
}
} // namespace rgn_test::stationary_cohort
