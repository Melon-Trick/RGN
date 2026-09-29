#include <beyond_the_stars/motion/agent/agent_profile.h>
#include <beyond_the_stars/motion/control/formation_motion_validation.h>
#include <beyond_the_stars/motion/control/motion_schedule_rollout.h>
#include <beyond_the_stars/motion/control/movement_controller.h>
#include <beyond_the_stars/motion/control/moving_formation_failure.h>
#include <beyond_the_stars/motion/control/moving_formation_modes.h>
#include <beyond_the_stars/motion/control/moving_formation_work.h>
#include <beyond_the_stars/motion/control/moving_layout_envelope.h>
#include <beyond_the_stars/motion/control/navigation_moving_formation.h>
#include <beyond_the_stars/motion/trajectory/motion_plan.h>
#include <beyond_the_stars/motion/trajectory/smoothing_mode.h>
#include <beyond_the_stars/navigation/foundation/memory/retained_memory_budget.h>
#include <beyond_the_stars/navigation/foundation/memory/shared_budget_allocator.h>
#include <beyond_the_stars/navigation/foundation/navigation_action.h>
#include <beyond_the_stars/navigation/foundation/navigation_domain.h>
#include <beyond_the_stars/navigation/foundation/navigation_transform.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/coordination/navigation_formation.h>
#include <beyond_the_stars/planning/coordination/navigation_reservations.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/planning/core/query_failure.h>
#include <beyond_the_stars/planning/core/query_interruption.h>
#include <beyond_the_stars/planning/core/query_options.h>
#include <beyond_the_stars/world/geometry/trajectory_constraint.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <memory>
#include <optional>
#include <span>
#include <utility>

namespace beyond_the_stars {
namespace {
using Failure = query_detail::QueryFailure;
using Reason = NavigationMovingFormationFailure;
using foundation_detail::SharedBudgetAllocator;
using foundation_detail::SharedBudgetVector;
using moving_formation_detail::widthMode;

/// The physical integrator runs on a scalar progress axis. Geometry is always certified on the
/// mapped world-space chords, independently of this bookkeeping constraint.
class ProgressSupport final : public TrajectoryConstraint {
public:
    explicit ProgressSupport(float length) : length_(length) {}
    TrajectoryConstraintStamp stamp() const override {
        return {navigation_domains::volume, 1, 0};
    }
    bool contains(Vec3 point) const override {
        return point.finite() && point.x >= 0 && point.x <= length_ && point.y == 0 && point.z == 0;
    }
    bool permitsSegment(Vec3 start, Vec3 end, float radius) const override {
        return radius == 0 && contains(start) && contains(end);
    }

private:
    float length_;
};

} // namespace
namespace moving_formation_detail {
std::optional<RetainedMemoryBudget::Reservation> Work::scratch(std::size_t count,
                                                               std::size_t bytes) {
    std::optional<RetainedMemoryBudget::Reservation> reservation;
    if (execution.memoryBudget) {
        if (count > std::numeric_limits<std::size_t>::max() / bytes)
            fail(PathStatus::budgetExceeded, Reason::interrupted);
        reservation = execution.memoryBudget->tryReserve(count * bytes);
        if (!reservation)
            fail(PathStatus::budgetExceeded, Reason::interrupted);
    }
    return reservation;
}

void Work::fail(PathStatus status, Reason reason) {
    result.failure = reason;
    throw Failure{status};
}

void Work::check() {
    const auto interrupted = query_detail::interruptionStatus(execution);
    if (interrupted != PathStatus::success)
        fail(interrupted, Reason::interrupted);
    if (result.checks >= settings.maximumChecks)
        fail(PathStatus::budgetExceeded, Reason::interrupted);
    ++result.checks;
}

bool Work::permits(std::size_t member, Vec3 from, Vec3 to, float additionalRadius) {
    check();
    result.failedAgent = agents[member].id;
    const auto& agent = agents[member];
    if (agent.terrain->stamp() != stamps[member])
        fail(PathStatus::staleVolume, Reason::terrain);
    return agent.terrain->permitsSegment(from, to, agent.clearanceRadius + additionalRadius);
}

bool Work::allPermit(Vec3 from, Vec3 to) {
    for (std::size_t member = 0; member < agents.size(); ++member)
        if (!permits(member, from, to))
            return false;
    return true;
}

float Work::width(const NavigationTransform& frame, float radius) {
    if (!allPermit(frame.translation, frame.translation))
        fail(PathStatus::noPath, Reason::terrain);
    const auto measure = [&](float sign) {
        float lower = 0, upper = settings.maximumProbeDistance;
        const auto permitted = [&](float offset) {
            return allPermit(frame.translation,
                             frame.translation + frame.right() * (offset * sign));
        };
        if (permitted(upper))
            return upper;
        while (upper - lower > settings.probeResolution) {
            const float middle = lower + (upper - lower) * .5F;
            if (middle == lower || middle == upper)
                break;
            if (permitted(middle))
                lower = middle;
            else
                upper = middle;
        }
        return lower;
    };
    // Shared layouts are centered; an asymmetric passage cannot donate its unused side.
    return 2 * std::min(measure(-1), measure(1)) + 2 * radius;
}

void Work::certifySeparation(std::span<const Vec3> from, std::span<const Vec3> to) {
    for (std::size_t a = 0; a < agents.size(); ++a)
        for (std::size_t b = a + 1; b < agents.size(); ++b) {
            check();
            if (!moving_formation_detail::separated(from[a] + agents[a].reservationOffset,
                                                    from[b] + agents[b].reservationOffset,
                                                    to[a] + agents[a].reservationOffset,
                                                    to[b] + agents[b].reservationOffset,
                                                    agents[a].reservationRadius,
                                                    agents[b].reservationRadius)) {
                result.failedAgent = agents[a].id;
                fail(PathStatus::noPath, Reason::separation);
            }
        }
}

NavigationMotionSchedule Work::progress(float length,
                                        const NavigationAgentProfile& driver,
                                        SharedBudgetVector<NavigationTimedPoint>& forecastPoints) {
    MovementControllerSettings tracking;
    tracking.waypointTolerance = std::max(1.e-6F, length * 1.e-5F);
    tracking.maximumPredictionSteps = 0;
    tracking.motionPlan.smoothing.mode = SmoothingMode::linear;
    tracking.motionPlan.fitting.agentRadius = 0;
    Path path;
    path.points.push_back({{0, 0, 0}});
    path.points.push_back({{length, 0, 0}});
    auto plan = MotionPlan::buildConstrained(
        std::move(path), std::make_shared<ProgressSupport>(length), 0, tracking.motionPlan);
    const auto controllerDomains = scratch(driver.domains.values().size(), sizeof(NavDomain));
    const auto controllerActions = scratch(driver.actions.values().size(), sizeof(NavAction));
    MovementController controller(driver, tracking);
    if (!controller.setMotionPlan(std::move(plan)))
        fail(PathStatus::noPath, Reason::dynamics);
    auto timing = settings.schedule;
    timing.startSeconds = result.tracks.front().points.back().seconds;
    timing.goalHoldSeconds = 0;
    if (result.steps >= timing.maximumSteps)
        fail(PathStatus::budgetExceeded, Reason::interrupted);
    timing.maximumSteps -= result.steps;

    const auto forecast =
        motion_detail::rolloutMotion(controller, {}, timing, forecastPoints, execution);
    result.steps += forecast.steps;
    if (forecast.status != PathStatus::success) {
        const auto interrupted = query_detail::interruptionStatus(execution);
        fail(forecast.status,
             interrupted != PathStatus::success || forecast.status == PathStatus::budgetExceeded
                 ? Reason::interrupted
                 : Reason::dynamics);
    }
    return forecast;
}

void Work::leg(std::span<const Vec3> targets) {
    auto origins = storage<Vec3>();
    auto displacements = storage<Vec3>();
    origins.reserve(agents.size());
    displacements.reserve(agents.size());
    float length = 0;
    for (std::size_t i = 0; i < agents.size(); ++i) {
        origins.push_back(result.tracks[i].points.back().position);
        displacements.push_back(targets[i] - origins.back());
        length = std::max(length, displacements.back().length());
        if (!permits(i, origins.back(), targets[i]))
            fail(PathStatus::noPath, Reason::terrain);
    }
    certifySeparation(origins, targets);
    if (length == 0)
        return;
    ++result.legs;

    const auto driverDomains = scratch(1, sizeof(NavDomain));
    NavigationAgentProfile driver{.domains = {navigation_domains::volume}, .actions = {}};
    driver.radius = 0;
    driver.maximumSpeed = driver.maximumAcceleration = driver.maximumDeceleration =
        driver.maximumJerk = std::numeric_limits<float>::max();
    const auto reduce = [&](float& value, float limit, float distance) {
        // Reserve numerical headroom; the final mapped commands still face the exact limit.
        const double scaled = .9 * double(limit) * double(length) / double(distance);
        value = std::min(
            value, static_cast<float>(std::min(scaled, double(std::numeric_limits<float>::max()))));
    };
    for (std::size_t i = 0; i < agents.size(); ++i) {
        const float distance = displacements[i].length();
        if (distance == 0)
            continue;
        const auto& profile = agents[i].profile;
        reduce(driver.maximumSpeed, profile.maximumSpeed, distance);
        reduce(driver.maximumAcceleration, profile.maximumAcceleration, distance);
        reduce(driver.maximumDeceleration, profile.maximumDeceleration, distance);
        reduce(driver.maximumJerk, profile.maximumJerk, distance);
    }
    auto forecastPoints = storage<NavigationTimedPoint>();
    const auto forecast = progress(length, driver, forecastPoints);
    const float end = forecast.terminal.position.x;
    if (end <= 0 || forecastPoints.size() < 2)
        fail(PathStatus::noPath, Reason::dynamics);
    if (!append(forecastPoints, end, [&](std::size_t member, float phase) {
            return std::optional{phase == 1 ? targets[member]
                                            : origins[member] + displacements[member] * phase};
        }))
        fail(PathStatus::noPath, Reason::dynamics);
}
} // namespace moving_formation_detail
using moving_formation_detail::Work;

bool NavigationMovingFormationSettings::valid() const noexcept {
    return formation.valid() && formation.shape != NavigationFormationShape::custom
           && widthMode(mode) && schedule.valid() && !schedule.braking
           && schedule.centerOffset == Vec3{} && schedule.goalHoldSeconds > 0
           && std::isfinite(maximumProbeDistance) && maximumProbeDistance > 0
           && std::isfinite(probeResolution) && probeResolution > 0
           && probeResolution <= maximumProbeDistance && std::isfinite(lookAheadDistance)
           && lookAheadDistance >= 0 && maximumFrames > 0 && maximumChecks > 0
           && moving_formation_detail::executor(executionMode) && fitting.valid()
           && smoothing.valid() && maximumRetimingPasses > 0 && std::isfinite(retimingScale)
           && retimingScale > 0 && retimingScale < 1;
}

NavigationMovingFormationResult
buildMovingFormation(std::span<const NavigationMovingFormationAgent> agents,
                     std::span<const NavigationTransform> guide,
                     const NavigationMovingFormationSettings& settings,
                     const QueryControl& execution) {
    Work work{settings,
              execution,
              agents,
              NavigationMovingFormationResult{execution.memoryBudget.get()},
              SharedBudgetVector<TrajectoryConstraintStamp>{
                  SharedBudgetAllocator<TrajectoryConstraintStamp>{execution.memoryBudget.get()}}};
    auto& result = work.result;
    result.timeStep = settings.schedule.timeStep;
    if (!settings.valid() || agents.empty() || guide.empty())
        return result;
    if (agents.size() > settings.formation.maximumAgents
        || agents.size() > settings.formation.maximumSlots
        || guide.size() > settings.maximumFrames) {
        result.status = PathStatus::budgetExceeded;
        result.failure = Reason::interrupted;
        return result;
    }
    try {
        float radius = 0;
        for (std::size_t i = 0; i < agents.size(); ++i) {
            const auto& member = agents[i];
            work.check();
            result.failedAgent = member.id;
            if (!member.id || !member.profile.valid() || !member.observed.valid()
                || !std::isfinite(member.clearanceRadius) || member.clearanceRadius < 0
                || !member.reservationOffset.finite() || !std::isfinite(member.reservationRadius)
                || member.reservationRadius < member.profile.radius)
                work.fail(PathStatus::invalidRequest, Reason::invalidInput);
            if (!member.terrain || member.profile.moveOnlyInFacingDirection
                || member.observed.velocity != Vec3{} || member.observed.acceleration != Vec3{})
                work.fail(PathStatus::invalidRequest, Reason::unsupportedCapability);
            for (std::size_t j = 0; j < i; ++j)
                if (agents[j].id == member.id)
                    work.fail(PathStatus::invalidRequest, Reason::invalidInput);
            const auto stamp = member.terrain->stamp();
            if (!stamp.domain.valid() || !stamp.source || !member.profile.supports(stamp.domain))
                work.fail(PathStatus::invalidRequest, Reason::unsupportedCapability);
            work.stamps.push_back(stamp);
            radius = std::max(radius, member.reservationRadius);
            auto points = work.storage<NavigationTimedPoint>();
            points.push_back({member.observed.position, settings.schedule.startSeconds});
            result.tracks.push_back({member.id,
                                     member.reservationRadius,
                                     std::move(points),
                                     stamp,
                                     member.reservationOffset});
        }
        auto distances = work.storage<double>(guide.size());
        for (std::size_t frame = 0; frame < guide.size(); ++frame) {
            result.failedFrame = frame;
            if (!guide[frame].valid())
                work.fail(PathStatus::invalidRequest, Reason::invalidInput);
            if (frame)
                distances[frame] =
                    distances[frame - 1]
                    + double(distance(guide[frame - 1].translation, guide[frame].translation));
            const auto measured = work.width(guide[frame], radius);
            result.frames.push_back({guide[frame], measured, measured});
        }
        const auto envelope = moving_formation_detail::layoutEnvelope(work, radius);
        auto targets = work.storage<SharedBudgetVector<Vec3>>();
        targets.reserve(guide.size());
        for (std::size_t frame = 0; frame < guide.size(); ++frame)
            targets.push_back(work.storage<Vec3>(agents.size()));
        for (std::size_t frame = 0; frame < guide.size(); ++frame) {
            result.failedFrame = frame;
            auto& output = result.frames[frame];
            float width = output.measuredWidth;
            // Expanding while the previous column tail is still inside the bottleneck can
            // sweep a follower through the wall even when the next layout fits. Keep the
            // restriction for the whole incoming leg, then expand from a cleared tail.
            const double incoming = frame ? distances[frame] - distances[frame - 1] : 0;
            // The slot frame can face against travel; its nominal tail then leads the guide.
            const auto projectedLead = [&](Vec3 travel) {
                return envelope.extent(guide[frame], travel);
            };
            double leading{}, trailing{};
            if (frame) {
                const auto travel = guide[frame].translation - guide[frame - 1].translation;
                leading = projectedLead(travel);
                trailing = projectedLead(travel * -1.F);
            }
            if (frame + 1 < guide.size()) {
                const auto travel = guide[frame + 1].translation - guide[frame].translation;
                leading = std::max(leading, projectedLead(travel));
                trailing = std::max(trailing, projectedLead(travel * -1.F));
            }
            for (std::size_t other = 0; other < guide.size(); ++other) {
                work.check();
                const double delta = distances[other] - distances[frame];
                if (delta >= -trailing - incoming
                    && delta <= double(settings.lookAheadDistance) + leading)
                    width = std::min(width, result.frames[other].measuredWidth);
            }
            auto layoutSettings = settings.formation;
            output.selectedWidth = widthMode(settings.mode)(layoutSettings.corridorWidth, width);
            layoutSettings.corridorWidth = output.selectedWidth;
            const auto layoutMemory = work.scratch(agents.size(), sizeof(NavigationFormationSlot));
            const auto layout = generateFormationLayout(
                agents.size(), radius, guide[frame], layoutSettings, execution);
            if (layout.status != PathStatus::success)
                work.fail(layout.status, Reason::terrain);
            output.shape = layout.shape;
            output.columns = layout.columns;
            output.narrowed = layout.narrowed;
            for (std::size_t i = 0; i < agents.size(); ++i)
                targets[frame][i] = layout.slots[i].position;
        }
        moving_formation_detail::executor(settings.executionMode)(work, guide, targets);
        for (auto& track : result.tracks) {
            work.check();
            auto end = track.points.back();
            end.seconds += settings.schedule.goalHoldSeconds;
            if (!std::isfinite(end.seconds) || end.seconds <= track.points.back().seconds)
                work.fail(PathStatus::invalidRequest, Reason::invalidInput);
            track.points.push_back(end);
        }
        for (std::size_t i = 0; i < agents.size(); ++i)
            if (agents[i].terrain->stamp() != work.stamps[i])
                work.fail(PathStatus::staleVolume, Reason::terrain);
        result.status = PathStatus::success;
        result.failure = Reason::none;
        result.failedAgent = 0;
        result.failedFrame = 0;
    } catch (...) {
        moving_formation_detail::classifyCurrentFailure(result.status, result.failure);
    }
    if (result.status != PathStatus::success) {
        result.tracks = work.storage<NavigationMovingFormationTrack>();
        result.frames = work.storage<NavigationMovingFormationFrame>();
    }
    return std::move(result);
}

} // namespace beyond_the_stars
