#pragma once

#include <rgn/engine/navigation_engine.h>
#include <rgn/engine/navigation_engine_settings.h>
#include <rgn/engine/navigation_engine_types.h>
#include <rgn/motion/trajectory/smoothing_mode.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/coordination/navigation_reservations.h>
#include <rgn/test_lab/physics/step.h>
#include <rgn/test_lab/physics_world.h>
#include <rgn/test_lab/scenario.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <iostream>
#include <limits>
#include <sstream>
#include <vector>

#include "../../src/physics/context.h"
#include "ground_attempt_journey.h"
#include "ground_goal_contract.h"
#include "ground_step_admission.h"
#include "ground_world_fixture.h"
#include "world_inputs_contract.h"

namespace rgn::test_lab::test::reserved_journey {
using ground::require;
enum class Invalidation {
    none,
    trackingRevision,
    sequenceRelease
};
struct Case {
    float scale;
    bool turn, reverse;
    SmoothingMode smoothing;
    Invalidation invalidation;
};
struct Frame {
    PhysicsState source;
    Vec3 target;
    float time, interval;
    ground::GroundStepKind kind;
    std::size_t work;
};
struct Trace {
    std::vector<Frame> frames;
    PhysicsState final;
    std::size_t work{}, elapsed{}, setup{};
};

// Bounded fixture recording only: no runtime report/cache, World borrow or
// alternate movement implementation. O(H) retained values for H admitted frames,
// capped by the two explicit leg deadlines. Vector allocation is fixture-owned.
class RecordingAdmission final : public ground::IGroundStepAdmission {
public:
    RecordingAdmission(Trace& trace,
                       const physics_detail::PhysicsBranchWork& work,
                       std::size_t maximum)
        : trace_(trace), work_(work), maximum_(maximum) {}
    [[nodiscard]] bool admit(const ground::GroundStepAdmissionRequest& request) const override {
        require(trace_.frames.size() < maximum_, "reference stays within its explicit frame cap");
        trace_.frames.push_back({request.source,
                                 request.target,
                                 request.time,
                                 request.interval,
                                 request.kind,
                                 work_.used()});
        return true;
    }

private:
    Trace& trace_;
    const physics_detail::PhysicsBranchWork& work_;
    std::size_t maximum_;
};

inline std::vector<NavigationTimedPoint> timedPoints(const Trace& trace) {
    require(!trace.frames.empty(), "complete reference has actual commanded frames");
    std::vector<NavigationTimedPoint> points;
    points.reserve(trace.frames.size() + 1);
    points.push_back({trace.frames.front().source.position, double(trace.frames.front().time)});
    for (const auto& frame : trace.frames) {
        require(points.back().position == frame.source.position
                    && points.back().seconds == double(frame.time),
                "acknowledged reference intervals form one continuous physical trajectory");
        points.push_back({frame.target, double(frame.time) + double(frame.interval)});
    }
    require(points.back().position == trace.final.position,
            "last prepared sweep is actually acknowledged at the final body position");
    return points;
}

// Replay a FIXED entire reference reservation, never reserve the just-chosen
// candidate or enlarge its tube to accommodate deviations. The same native
// checkStep contract admits tracking and certified stopping/arrival sweeps.
// Explicit test-host invalidation occurs before querying, not as a navigation
// recovery. Raw reservation status is retained; a rejected gate is terminal.
class ReservedAdmission final : public ground::IGroundStepAdmission {
public:
    ReservedAdmission(const Trace& reference,
                      const physics_detail::PhysicsBranchWork& work,
                      float radius,
                      Invalidation invalidation)
        : reference_(reference), work_(work), radius_(radius), invalidation_(invalidation),
          table_(settings(reference)) {
        const auto points = timedPoints(reference);
        require(table_.advance(1, points.front().seconds) == ReservationStatus::success
                    && table_.reserve(1, 1, radius_, points).status == ReservationStatus::success,
                "entire reference round trip reserved once before replay");
        if (invalidation_ != Invalidation::none) {
            const auto kind = invalidation_ == Invalidation::trackingRevision
                                  ? ground::GroundStepKind::tracking
                                  : ground::GroundStepKind::sequence;
            const auto found =
                std::find_if(reference.frames.begin(), reference.frames.end(), [&](const Frame& f) {
                    return f.kind == kind && f.source.velocity != Vec3{};
                });
            require(found != reference.frames.end(),
                    "negative witness has an actually moving source");
            rejectAt = std::size_t(found - reference.frames.begin());
        }
    }
    [[nodiscard]] bool admit(const ground::GroundStepAdmissionRequest& request) const override {
        if (closed)
            return false;
        require(accepted < reference_.frames.size(), "no unreserved extra physical frame");
        const auto& expected = reference_.frames[accepted];
        require(sameInputState(request.source, expected.source) && request.target == expected.target
                    && request.time == expected.time && request.interval == expected.interval
                    && request.kind == expected.kind && work_.used() == expected.work,
                "same actual source, prepared sweep and cumulative work as independent journey");
        require(table_.advance(1, double(request.time)) == ReservationStatus::success,
                "reservation clock follows actual acknowledged physical time");
        if (accepted == rejectAt) {
            const auto status = invalidation_ == Invalidation::trackingRevision
                                    ? table_.advance(2, double(request.time))
                                    : table_.release(1, 1);
            require(status == ReservationStatus::success,
                    "explicit test-host reservation invalidation");
        }
        refusal =
            table_.checkStep(1,
                             1,
                             radius_,
                             {request.source.position, double(request.time)},
                             {request.target, double(request.time) + double(request.interval)});
        ++queries;
        if (refusal.status != ReservationStatus::success) {
            closed = true;
            return false;
        }
        ++accepted;
        return true;
    }
    mutable std::size_t accepted{}, queries{};
    std::size_t rejectAt{std::numeric_limits<std::size_t>::max()};
    mutable bool closed{};
    mutable NavigationReservationConflict refusal;

private:
    static NavigationReservationSettings settings(const Trace& trace) {
        NavigationReservationSettings result;
        result.maximumAgents = 1;
        result.maximumPoints = trace.frames.size() + 1;
        return result;
    }
    const Trace& reference_;
    const physics_detail::PhysicsBranchWork& work_;
    float radius_;
    Invalidation invalidation_;
    mutable NavigationReservations table_;
};

template <class Consumer>
auto withJourney(const Case& value, Consumer&& consume) {
    return ground::withFixture(
        value.scale,
        value.turn,
        value.reverse,
        false,
        value.smoothing,
        [&](const Scenario& scenario,
            const NavigationAgentSettings& settings,
            NavigationEngine& engine,
            NavigationEngineAgentHandle agent,
            PhysicsWorld& world,
            Vec3 offset) {
            const auto setup = ground::restingSource(world, scenario);
            std::ostringstream trace;
            ground::AttemptJourney journey{
                scenario,
                settings,
                engine,
                agent,
                world,
                offset,
                trace,
                physics_detail::PhysicsBranchWork{2 * scenario.maximumSteps * 20000},
                64,
                8,
                true};
            journey.elapsed = setup.ticks;
            journey.previousVelocity = setup.previous;
            return consume(journey, setup.ticks);
        });
}
inline bool roundTrip(ground::AttemptJourney& journey) {
    return journey.travel(journey.scenario.agent.goal, 0)
           && journey.travel(journey.scenario.agent.start, 1);
}
inline Trace record(const Case& value) {
    return withJourney(value, [&](ground::AttemptJourney& journey, std::size_t setup) {
        Trace result;
        result.setup = setup;
        RecordingAdmission record{result, journey.work, 2 * journey.scenario.maximumSteps};
        journey.stepAdmission = &record;
        require(roundTrip(journey), "independent physical reference completes both ordered legs");
        result.work = journey.work.used();
        result.elapsed = journey.elapsed;
        result.final = journey.world.state();
        require(result.frames.size() == result.elapsed - result.setup
                    && result.final.velocity == Vec3{} && journey.previousVelocity == Vec3{},
                "every reference admission has a real acknowledged frame and final rest");
        return result;
    });
}
inline void verify(const Case& value, const Trace& reference) {
    withJourney(value, [&](ground::AttemptJourney& journey, std::size_t setup) {
        const auto radius = journey.scenario.agent.radius + journey.scenario.agent.halfHeight;
        ReservedAdmission reserved{reference, journey.work, radius, value.invalidation};
        journey.stepAdmission = &reserved;
        const bool completed = roundTrip(journey);
        require(completed == (value.invalidation == Invalidation::none)
                    && journey.elapsed - setup == reserved.accepted,
                "only admitted actual applications advance the physical clock");
        if (completed) {
            require(reserved.accepted == reference.frames.size() && !reserved.closed
                        && journey.work.used() == reference.work
                        && journey.elapsed == reference.elapsed
                        && sameInputState(journey.world.state(), reference.final),
                    "reserved round trip retains every response, work credit and final rest");
        } else {
            const auto& refused = reference.frames[reserved.rejectAt];
            const auto wanted = value.invalidation == Invalidation::trackingRevision
                                    ? ReservationStatus::stale
                                    : ReservationStatus::invalidRequest;
            require(
                reserved.closed && reserved.refusal.status == wanted
                    && reserved.accepted == reserved.rejectAt
                    && sameInputState(journey.world.state(), refused.source)
                    && journey.world.state().velocity != Vec3{},
                "raw admission refusal leaves the actually moving body unchanged, never parked");
            const auto credits = journey.work.used(), queries = reserved.queries;
            require(
                !reserved.admit(
                    {refused.source, refused.target, refused.time, refused.interval, refused.kind})
                    && reserved.queries == queries && journey.work.used() == credits,
                "terminal gate cannot query again, replay or renew credits");
        }
        std::cout << "reserved_physical_journey_case category=" << int(value.invalidation)
                  << " scale=" << value.scale << " turn=" << value.turn
                  << " reverse=" << value.reverse << " smoothing=" << int(value.smoothing)
                  << " completed=" << completed << " applications=" << reserved.accepted
                  << " reference=" << reference.frames.size() << " work=" << journey.work.used()
                  << " reservation=" << int(reserved.refusal.status) << '\n';
    });
}
inline void run() {
    std::cout << "reserved_physical_journey_contract_begin\n";
    const std::array cases{
        Case{.5F, false, false, SmoothingMode::linear, Invalidation::none},
        Case{1.F, true, true, SmoothingMode::cubicHermite, Invalidation::none},
        Case{2.F, false, true, SmoothingMode::gradientDescentNaturalSpline, Invalidation::none},
        Case{1.F, true, false, SmoothingMode::linear, Invalidation::trackingRevision},
        Case{.5F,
             true,
             true,
             SmoothingMode::gradientDescentNaturalSpline,
             Invalidation::sequenceRelease}};
    for (const auto& value : cases) {
        const auto reference = record(value);
        verify(value, reference);
    }
    std::cout << "reserved_physical_journey_contract cases=5 round_trips=3 refusals=2\n";
}
} // namespace rgn::test_lab::test::reserved_journey
