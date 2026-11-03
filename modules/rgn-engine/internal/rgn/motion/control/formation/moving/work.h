#pragma once
#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/framework/memory/shared_budget_allocator.h>
#include <rgn/motion/agent/agent_profile.h>
#include <rgn/motion/control/formation/motion_validation.h>
#include <rgn/motion/control/formation/separation_workspace.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/navigation_motion_schedule.h>
#include <rgn/motion/control/navigation_moving_formation.h>
#include <rgn/navigation/foundation/navigation_transform.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/coordination/navigation_reservations.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/core/query_options.h>
#include <rgn/world/geometry/trajectory_constraint.h>

#include <cmath>
#include <cstddef>
#include <optional>
#include <span>
#include <utility>
namespace rgn::moving_formation_detail {
using Reason = NavigationMovingFormationFailure;
using foundation_detail::SharedBudgetAllocator;
using foundation_detail::SharedBudgetVector;
struct Work {
    const NavigationMovingFormationSettings& settings;
    const QueryControl& execution;
    std::span<const NavigationMovingFormationAgent> agents;
    NavigationMovingFormationResult result;
    SharedBudgetVector<TrajectoryConstraintStamp> stamps;
    SharedBudgetVector<FormationSweepBounds> separationBounds{storage<FormationSweepBounds>()};
    template <class T>
    SharedBudgetVector<T> storage(std::size_t count = 0) const {
        return SharedBudgetVector<T>(count, SharedBudgetAllocator<T>{execution.memoryBudget.get()});
    }
    template <class Mapper>
    bool append(std::span<const NavigationTimedPoint> forecast, float end, Mapper&& map) {
        const auto originalSize = result.tracks.front().points.size();
        if (!appendPhysical(forecast, end, std::forward<Mapper>(map))) {
            for (auto& track : result.tracks)
                track.points.resize(originalSize);
            return false;
        }
        certifyAppended(originalSize);
        return true;
    }
    // A retiming attempt must satisfy every member's dynamics before expensive terrain
    // and swept-pair certification. Provisional points remain in the unpublished result.
    template <class Mapper>
    bool appendPhysical(std::span<const NavigationTimedPoint> forecast, float end, Mapper&& map) {
        auto velocity = storage<Vec3>(agents.size());
        auto acceleration = storage<Vec3>(agents.size());
        auto previous = storage<Vec3>(agents.size());
        auto next = storage<Vec3>(agents.size());
        float previousPhase = 0;
        for (std::size_t point = 1; point < forecast.size(); ++point) {
            // Rollout steps already bound these kinematic samples. Charge the prepass
            // once per sample; terrain queries and pair tests keep their own quotas.
            check();
            const float phase = forecast[point].position.x / end;
            if (!std::isfinite(phase) || phase < previousPhase || phase > 1)
                return false;
            previousPhase = phase;
            for (std::size_t member = 0; member < agents.size(); ++member) {
                previous[member] = result.tracks[member].points.back().position;
                const auto mapped = map(member, phase);
                if (!mapped)
                    fail(PathStatus::invalidRequest, Reason::unsupportedCapability);
                next[member] = *mapped;
                MovementState observed;
                observed.position = previous[member];
                observed.velocity = velocity[member];
                observed.acceleration = acceleration[member];
                const auto physical = moving_formation_detail::physicalStep(
                    agents[member].profile, observed, next[member], settings.schedule.timeStep);
                if (!physical)
                    return false;
                velocity[member] = physical->velocity;
                acceleration[member] = physical->acceleration;
            }
            for (std::size_t member = 0; member < agents.size(); ++member)
                result.tracks[member].points.push_back({next[member], forecast[point].seconds});
        }
        for (std::size_t member = 0; member < agents.size(); ++member)
            if (velocity[member] != Vec3{} || acceleration[member] != Vec3{})
                return false;
        return true;
    }
    void certifyAppended(std::size_t originalSize);
    std::optional<RetainedMemoryBudget::Reservation> scratch(std::size_t count, std::size_t bytes);
    [[noreturn]] void fail(PathStatus status, Reason reason);
    void check();
    bool permits(std::size_t member, Vec3 from, Vec3 to, float additionalRadius = 0);
    bool allPermit(Vec3 from, Vec3 to);
    float width(const NavigationTransform& frame, float radius);
    void certifySeparation(std::span<const Vec3> from, std::span<const Vec3> to);
    // Synchronous scalar forecast for a finite positive length. Success reaches
    // exactly that endpoint with at least two timed samples; invalid/unrepresented
    // progress throws QueryFailure(noPath, dynamics). Consumes cumulative schedule
    // steps without refund. World mapping/support/dynamics are certified by append.
    // For S rollout steps, O(S) time and retained samples; controller callbacks,
    // allocation and downstream certification keep their own costs/contracts.
    NavigationMotionSchedule progress(float length,
                                      const NavigationAgentProfile& driver,
                                      SharedBudgetVector<NavigationTimedPoint>& points);
    void leg(std::span<const Vec3> targets);
};
using Targets = SharedBudgetVector<Vec3>;
/// Borrowed execution contract for one build transaction. The executor may append only to
/// Work's unpublished result and must use its shared support, dynamics, separation and budget
/// checks. It must not retain Work/spans or reenter the same Work. QueryFailure carries a
/// PathStatus; allocation failures are translated by the outer transaction. Reservation
/// admission and publication happen only after the complete execution succeeds.
using Executor = void (*)(Work&, std::span<const NavigationTransform>, std::span<const Targets>);
[[nodiscard]] Executor executor(NavigationMovingFormationExecution mode) noexcept;
void executeContinuous(Work&, std::span<const NavigationTransform>, std::span<const Targets>);
void executeStopped(Work&, std::span<const NavigationTransform>, std::span<const Targets>);
} // namespace rgn::moving_formation_detail
