#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/motion/agent/agent_profile.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/movement_preparation.h>
#include <rgn/motion/control/navigation_motion_schedule.h>
#include <rgn/motion/control/reserved_movement_continuation.h>
#include <rgn/motion/trajectory/motion_plan.h>
#include <rgn/motion/trajectory/smoothing_mode.h>
#include <rgn/navigation/foundation/navigation_domain.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/coordination/navigation_reservations.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/core/query_options.h>
#include <rgn/world/geometry/trajectory_constraint.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <functional>
#include <iostream>
#include <limits>
#include <memory>
#include <stdexcept>
#include <utility>
#include <vector>

namespace {
using namespace rgn;
using Status = MovementContinuationStatus;
constexpr float dt = .03125F;
void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
class Support final : public TrajectoryConstraint {
public:
    mutable std::function<void()> callback;
    mutable std::function<void()> stampCallback;
    mutable std::uint64_t revision{1};
    TrajectoryConstraintStamp stamp() const override {
        if (stampCallback) {
            auto invoke = std::move(stampCallback);
            stampCallback = {};
            invoke();
        }
        return {navigation_domains::volume, 1, revision};
    }
    bool contains(Vec3 value) const override {
        return value.finite();
    }
    bool permitsSegment(Vec3 a, Vec3 b, float radius) const override {
        if (callback) {
            auto invoke = std::move(callback);
            callback = {};
            invoke();
        }
        return a.finite() && b.finite() && radius >= 0;
    }
};
struct Fixture {
    std::shared_ptr<Support> support = std::make_shared<Support>();
    std::shared_ptr<NavigationReservations> table = std::make_shared<NavigationReservations>();
    std::array<MovementController, 2> controllers;
    std::array<NavigationMotionSchedule, 2> forecasts;
    std::array<std::vector<NavigationTimedPoint>, 3> schedules;
    std::array<ReservedMovementMember, 3> members;
    std::array<ReservedMovementObservation, 3> observations;
    explicit Fixture(float scale = 1,
                     bool reverse = false,
                     SmoothingMode smoothing = SmoothingMode::cubicHermite) {
        const std::array starts{
            Vec3{0, 0, 0} * scale, Vec3{0, 3, 0} * scale, Vec3{0, 6, 0} * scale};
        const Vec3 direction{reverse ? -1.F : 1.F, 0, 0};
        std::size_t total{};
        for (std::size_t i = 0; i < 2; ++i) {
            Path path;
            path.points = {{starts[i]}, {starts[i] + direction * (2 * scale)}};
            MotionPlanSettings fitting;
            fitting.smoothing.mode = smoothing;
            fitting.fitting.agentRadius = .1F * scale;
            NavigationAgentProfile agent;
            agent.domains = {navigation_domains::volume};
            agent.radius = .1F * scale;
            agent.maximumSpeed = 2 * scale;
            agent.maximumAcceleration = 4 * scale;
            agent.maximumDeceleration = 4 * scale;
            agent.maximumJerk = 8 * scale;
            MovementControllerSettings tracking;
            tracking.waypointTolerance = .05F * scale;
            tracking.arrivalTolerance = .05F * scale;
            tracking.lookAheadDistance = 2 * scale;
            tracking.slowdownDistance = 2 * scale;
            controllers[i] = MovementController(agent, tracking);
            require(controllers[i].setMotionPlan(
                        MotionPlan::buildConstrained(path, support, 0, fitting)),
                    "fixture plan");
            MovementState initial;
            initial.position = starts[i];
            initial.forward = direction;
            members[i] = {&controllers[i], {}, initial, 7};
            observations[i] = {i + 1, 7, initial};
            forecasts[i] = buildMotionSchedule(
                controllers[i],
                initial,
                NavigationMotionScheduleSettings{}.step(dt).steps(2048).hold(0));
            require(forecasts[i].status == PathStatus::success, "fixture forecast");
            auto& schedule = schedules[i];
            schedule.push_back({initial.position, 0});
            const double departure = static_cast<double>(total) * static_cast<double>(dt);
            if (total)
                schedule.push_back({initial.position, departure});
            for (std::size_t p = 1; p < forecasts[i].points.size(); ++p)
                schedule.push_back(
                    {forecasts[i].points[p].position, departure + forecasts[i].points[p].seconds});
            total += forecasts[i].steps;
        }
        const double horizon = static_cast<double>(total + 2) * static_cast<double>(dt);
        for (std::size_t i = 0; i < 2; ++i)
            schedules[i].push_back({schedules[i].back().position, horizon});
        schedules[2] = {{starts[2], 0}, {starts[2], horizon}};
        members[2].initial.position = starts[2];
        members[2].revision = 7;
        observations[2] = {3, 7, members[2].initial};
        std::array<NavigationReservationRequest, 3> requests;
        require(table->advance(1, 0) == ReservationStatus::success, "fixture clock");
        for (std::size_t i = 0; i < 3; ++i) {
            requests[i] = {i + 1, .1F * scale, schedules[i]};
            members[i].execution.source(table).owner(1, i + 1).body(.1F * scale);
        }
        require(table->reserveAll(1, requests).status == ReservationStatus::success,
                "fixture publication");
    }
    ReservedMovementContinuation capture(const QueryControl& control = {}) {
        return ReservedMovementContinuation::capture(members, dt, control);
    }
};
void playback() {
    std::size_t variants{};
    for (const auto scale : {.5F, 1.F, 4.F})
        for (const bool reverse : {false, true})
            for (const auto mode : {SmoothingMode::linear, SmoothingMode::cubicHermite}) {
                Fixture input(scale, reverse, mode);
                auto owner = input.capture();
                require(owner.info().active, "capture ready");
                const auto count = input.forecasts[0].steps + input.forecasts[1].steps + 1;
                // The new owner is independent of source controller lifetimes/mutation.
                input.controllers[0].clear();
                input.controllers[1].clear();
                std::array<ReservedMovementStep, 3> out;
                std::size_t waits{};
                for (std::size_t tick = 0; tick < count; ++tick) {
                    require(
                        input.table->advance(1, static_cast<double>(tick) * static_cast<double>(dt))
                            == ReservationStatus::success,
                        "playback clock");
                    auto ordered = input.observations;
                    if (tick % 2)
                        std::swap(ordered[0], ordered[2]);
                    const auto result = owner.step(ordered, out);
                    require(result.status == Status::success && result.active
                                && result.steps == tick + 1,
                            "whole frame admitted");
                    for (std::size_t i = 0; i < 3; ++i) {
                        require(out[i].identity == i + 1 && out[i].controlled == (i < 2),
                                "stable captured output order");
                        if (i == 2)
                            require(out[i].next.position == input.members[i].initial.position
                                        && !out[i].movement.valid,
                                    "fixed body preserved without fake controller");
                        input.observations[i].state = out[i].next;
                        waits += out[i].waiting;
                    }
                }
                require(waits > count && out[0].movement.reachedPathEnd
                            && out[1].movement.reachedPathEnd,
                        "real waits and native rested completions");
                require(out[0].next.position == input.forecasts[0].terminal.position
                            && out[1].next.position == input.forecasts[1].terminal.position,
                        "forecast terminal identity");
                auto alias = owner;
                alias.revoke();
                require(!owner.info().active, "aliases share revocation");
                ++variants;
            }
    std::cout << "continuation_playback_variants=" << variants << '\n';
}
void brakingPipelineCase(float scale, bool reverse, SmoothingMode smoothing) {
    Fixture input(scale, reverse, smoothing);
    auto table = std::make_shared<NavigationReservations>();
    require(table->advance(1, 0) == ReservationStatus::success && table->info().agents == 0,
            "initial braking needs no preexisting reservation");
    std::array<PreparedMovementController, 2> prepared;
    std::array<std::vector<NavigationTimedPoint>, 3> tracks;
    auto members = input.members;
    auto observed = input.observations;
    std::size_t spent{};
    double end{};
    constexpr std::size_t forecastLimit = 2048;
    for (std::size_t i = 0; i < 2; ++i) {
        const auto& profile = input.controllers[i].agent();
        const Vec3 axis{reverse ? -1.F : 1.F, 0, 0};
        observed[i].state.velocity = axis * (profile.maximumSpeed / 2);
        observed[i].state.acceleration = axis * (profile.maximumAcceleration / 2);
        const std::array modes{input.controllers[i].predictionMode()};
        prepared[i] = prepareMovementController(input.controllers[i],
                                                observed[i].state,
                                                modes,
                                                NavigationMotionScheduleSettings{}
                                                    .step(dt)
                                                    .steps(forecastLimit - spent)
                                                    .hold(0)
                                                    .brake());
        require(bool(prepared[i]) && prepared[i].controller()->isBraking(),
                "private braking forecast retains the matching initial controller");
        spent += prepared[i].diagnostics().physicalSteps;
        require(spent < forecastLimit && !input.controllers[i].isBraking(),
                "one cumulative allowance and unchanged live controller");
        members[i].controller = prepared[i].controller();
        for (std::size_t p = 0; p < prepared[i].pointCount(); ++p)
            tracks[i].push_back(*prepared[i].point(p));
        end = std::max(end, tracks[i].back().seconds);
    }
    end += static_cast<double>(dt);
    tracks[2].push_back({observed[2].state.position, 0});
    std::array<NavigationReservationRequest, 3> requests;
    for (std::size_t i = 0; i < 3; ++i) {
        tracks[i].push_back({tracks[i].back().position, end});
        requests[i] = {i + 1, members[i].execution.radius, tracks[i]};
        members[i].execution.source(table);
        members[i].initial = observed[i].state;
    }
    require(table->reserveAll(1, requests).status == ReservationStatus::success,
            "complete initial braking group publishes atomically");
    auto unsafe = requests;
    unsafe[1].points = tracks[0];
    const auto accepted = table->info();
    require(table->reserveAll(1, unsafe).status == ReservationStatus::conflict
                && table->info().agents == accepted.agents
                && table->info().points == accepted.points,
            "unsafe replacement preserves the accepted complete braking group");
    auto owner = ReservedMovementContinuation::capture(members, dt);
    require(owner.info().active && owner.info().controlled == 2,
            "braking execution is captured before changing host states");
    std::array<ReservedMovementStep, 3> out;
    std::size_t frames{};
    while (observed[0].state.velocity != Vec3{} || observed[0].state.acceleration != Vec3{}
           || observed[1].state.velocity != Vec3{} || observed[1].state.acceleration != Vec3{}) {
        require(frames < forecastLimit
                    && table->advance(1, owner.info().nextSeconds) == ReservationStatus::success,
                "braking execution preserves its clock and bounded horizon");
        require(owner.step(observed, out).status == Status::success,
                "one native braking frame is admitted for the whole group");
        require(!out[2].controlled && out[2].next.position == input.observations[2].state.position
                    && out[2].next.velocity == Vec3{} && out[2].next.acceleration == Vec3{},
                "fixed occupation remains fixed throughout braking");
        for (std::size_t i = 0; i < 3; ++i)
            observed[i].state = out[i].next;
        ++frames;
    }
    require(frames > 0 && owner.info().steps == frames,
            "nonzero velocity and acceleration reach real rest without clearing momentum");
    for (std::size_t i = 0; i < 2; ++i)
        require(observed[i].state.position == prepared[i].terminal().position,
                "braking playback reaches its actual native forecast terminal");
}
void brakingPipeline() {
    for (const auto scale : {.5F, 1.F, 4.F})
        for (const bool reverse : {false, true})
            for (const auto smoothing : {SmoothingMode::linear, SmoothingMode::cubicHermite})
                brakingPipelineCase(scale, reverse, smoothing);
    std::cout << "initial_braking_pipeline_variants=12\n";
}
void refusals() {
    Fixture input;
    auto owner = input.capture();
    std::array<ReservedMovementStep, 3> out;
    for (auto& value : out)
        value.identity = 999;
    require(owner.step(input.observations, std::span{out}.first(2)).status == Status::invalidRequest
                && owner.info().active,
            "short capacity retryable");
    auto duplicated = input.observations;
    duplicated[2] = duplicated[0];
    require(owner.step(duplicated, out).status == Status::invalidRequest && owner.info().active,
            "duplicate observations retryable");
    require(out[0].identity == 999 && out[2].identity == 999, "malformed input publishes nothing");
    require(owner.step(input.observations, out).status == Status::success,
            "corrected same frame accepted");
    const auto advanced = owner.info();
    require(owner.step(input.observations, out).status == Status::stale && !owner.info().active,
            "old observations revoke before duplicate application");
    require(owner.info().steps == advanced.steps, "refusal consumes no progress");
    Fixture signedZero;
    auto exact = signedZero.capture();
    signedZero.observations[0].state.velocity.x = -0.F;
    require(exact.step(signedZero.observations, out).status == Status::stale,
            "signed zero identity preserved");
    Fixture fixed;
    fixed.members[2].initial.velocity.x = 1;
    const auto unsupported = fixed.capture().info();
    require(unsupported.status == Status::unsupportedCapability && !unsupported.members
                && !unsupported.controlled,
            "moving null intention unsupported");
    Fixture duplicate;
    duplicate.members[2].execution.identity = 1;
    require(duplicate.capture().info().status == Status::invalidRequest,
            "duplicate bindings refused");
}
void callbacks() {
    for (int kind = 0; kind < 4; ++kind) {
        Fixture input;
        auto owner = input.capture();
        std::array<ReservedMovementStep, 3> out;
        for (auto& value : out)
            value.identity = 999;
        auto flag = std::make_shared<std::atomic_bool>(false);
        if (kind == 3) {
            QueryControl control;
            control.cancellationFlag = flag;
            owner = input.capture(control);
        }
        input.support->callback = [&] {
            input.support->callback = {};
            if (kind == 0)
                owner.revoke();
            if (kind == 1)
                ++input.support->revision;
            if (kind == 2)
                throw std::runtime_error("foreign source exception");
            if (kind == 3)
                flag->store(true);
        };
        bool threw{};
        MovementContinuationInfo result;
        try {
            result = owner.step(input.observations, out);
        } catch (const std::runtime_error&) {
            threw = true;
        }
        require((kind == 2) == threw, "foreign exception propagation");
        require(!owner.info().active && owner.info().steps == 0 && out[0].identity == 999
                    && out[2].identity == 999,
                "callback refusal has no group prefix");
        if (!threw)
            require(result.status
                        == (kind == 0   ? Status::revoked
                            : kind == 1 ? Status::stale
                                        : Status::cancelled),
                    "typed callback refusal");
    }
    Fixture captured;
    captured.support->stampCallback = [&] {
        captured.controllers[1].clear();
        captured.members[0].initial.position.x += 10;
    };
    auto frozen = captured.capture();
    std::array<ReservedMovementStep, 3> output;
    require(frozen.info().active
                && frozen.step(captured.observations, output).status == Status::success,
            "all source values/controllers freeze before the first foreign callback");
    Fixture throwing;
    auto budget = std::make_shared<RetainedMemoryBudget>(1 << 20);
    QueryControl control;
    control.memoryBudget = budget;
    throwing.support->stampCallback = [] { throw std::length_error("foreign stamp length error"); };
    bool propagated{};
    try {
        static_cast<void>(throwing.capture(control));
    } catch (const std::length_error&) {
        propagated = true;
    }
    require(propagated && budget->used() == 0,
            "foreign extent exception propagates after freeing the unpublished capture");
}
void budgets() {
    Fixture input;
    for (std::size_t limit : {std::size_t{0}, std::size_t{1}, std::size_t{128}}) {
        auto budget = std::make_shared<RetainedMemoryBudget>(limit);
        QueryControl control;
        control.memoryBudget = budget;
        require(input.capture(control).info().status == Status::budgetExceeded
                    && budget->used() == 0,
                "failed captures release every credit");
    }
    auto budget = std::make_shared<RetainedMemoryBudget>(1 << 20);
    auto flag = std::make_shared<std::atomic_bool>(false);
    QueryControl control;
    control.memoryBudget = budget;
    control.runtimeCancellationFlags.push_back(flag);
    {
        auto owner = input.capture(control);
        require(owner.info().active && budget->used() > 0, "owned metadata admitted");
        control.runtimeCancellationFlags.clear();
        flag->store(true);
        std::array<ReservedMovementStep, 3> out;
        require(owner.step(input.observations, out).status == Status::cancelled,
                "captured signals retained independently");
    }
    require(budget->used() == 0, "last owner frees every credit");
    control.cancellationFlag = flag;
    control.memoryBudget = std::make_shared<RetainedMemoryBudget>(0);
    require(input.capture(control).info().status == Status::cancelled,
            "cancellation precedes admission");
    std::size_t retained{};
    {
        auto measured = std::make_shared<RetainedMemoryBudget>(1 << 20);
        QueryControl admitted;
        admitted.memoryBudget = measured;
        auto owner = input.capture(admitted);
        require(owner.info().active, "measure exact owner admission");
        retained = measured->used();
    }
    for (const auto limit : {retained - 1, retained}) {
        auto exact = std::make_shared<RetainedMemoryBudget>(limit);
        QueryControl admitted;
        admitted.memoryBudget = exact;
        {
            auto owner = input.capture(admitted);
            require(owner.info().active == (limit == retained), "exact admission boundary");
        }
        require(exact->used() == 0, "partial and complete captures release credits");
    }
}
void authority() {
    std::array<ReservedMovementStep, 3> output;
    for (auto& value : output)
        value.identity = 999;
    Fixture clock;
    auto skipped = clock.capture();
    require(clock.table->advance(1, static_cast<double>(dt)) == ReservationStatus::success,
            "advance past expected clock");
    require(skipped.step(clock.observations, output).status == Status::stale
                && !skipped.info().steps,
            "skipped frame revokes without progress");
    Fixture intention;
    auto changed = intention.capture();
    ++intention.observations[1].revision;
    require(changed.step(intention.observations, output).status == Status::stale,
            "changed intention revokes whole group");
    Fixture fixed;
    auto replaced = fixed.capture();
    for (auto& point : fixed.schedules[2])
        point.position.y += 10;
    require(fixed.table->reserve(1, 3, .1F, fixed.schedules[2]).status
                == ReservationStatus::success,
            "replace a fixed occupation in the same generation");
    require(replaced.step(fixed.observations, output).status == Status::rejected
                && !replaced.info().steps,
            "final fixed-member certificate refuses the complete frame");
    require(output[0].identity == 999 && output[2].identity == 999,
            "authority refusals publish no controlled prefix");
    Fixture callback;
    auto reentrant = callback.capture();
    callback.support->callback = [&] {
        std::array<ReservedMovementStep, 3> nested;
        require(reentrant.step(callback.observations, nested).status == Status::invalidRequest
                    && reentrant.info().active && !reentrant.info().steps,
                "reentrant proposal is refused without corrupting the outer frame");
    };
    require(reentrant.step(callback.observations, output).status == Status::success,
            "outer frame commits once after a reentrant refusal");
    QueryControl expired;
    expired.deadline = std::chrono::steady_clock::time_point::min();
    require(callback.capture(expired).info().status == Status::timedOut,
            "absolute deadline refusal before admission");

    // At this large absolute time binary64 cannot represent this full small dt.
    // Refuse the clock capability rather than allow a zero interval or epsilon.
    const double base = std::ldexp(1., 60);
    auto table = std::make_shared<NavigationReservations>(
        NavigationReservationSettings{}.agents(1).points(2));
    const std::array<NavigationTimedPoint, 2> held{
        {{{}, base}, {{}, std::nextafter(base, base * 2)}}};
    require(table->advance(1, base) == ReservationStatus::success
                && table->reserve(1, 1, .1F, held).status == ReservationStatus::success,
            "large absolute clock fixture");
    const std::array<ReservedMovementMember, 1> members{
        {{nullptr, NavigationReservationExecution{}.source(table).owner(1, 1).body(.1F), {}, 1}}};
    auto owner = ReservedMovementContinuation::capture(members, dt);
    const std::array<ReservedMovementObservation, 1> observed{{{1, 1, {}}}};
    std::array<ReservedMovementStep, 1> result;
    require(owner.info().active
                && owner.step(observed, result).status == Status::unsupportedCapability,
            "unrepresentable exact clock explicitly unsupported");
    std::cout << "continuation_authority_cases=6\n";
}
void clockIntervals() {
    const auto verify = [](double base, float quantum, bool exact) {
        auto table = std::make_shared<NavigationReservations>(
            NavigationReservationSettings{}.agents(1).points(2));
        const double horizon = std::nextafter(base + 2 * static_cast<double>(quantum),
                                              std::numeric_limits<double>::infinity());
        const std::array<NavigationTimedPoint, 2> held{{{{}, base}, {{}, horizon}}};
        require(table->advance(1, base) == ReservationStatus::success
                    && table->reserve(1, 1, .1F, held).status == ReservationStatus::success,
                "absolute clock fixture");
        const std::array<ReservedMovementMember, 1> members{
            {{nullptr,
              NavigationReservationExecution{}.source(table).owner(1, 1).body(.1F),
              {},
              1}}};
        auto owner = ReservedMovementContinuation::capture(members, quantum);
        const std::array<ReservedMovementObservation, 1> observed{{{1, 1, {}}}};
        std::array<ReservedMovementStep, 1> output;
        output[0].identity = 999;
        require(owner.info().active, "clock capture is available before the first interval");
        const auto result = owner.step(observed, output);
        require(result.status == (exact ? Status::success : Status::unsupportedCapability),
                "a rounded absolute interval must not authorize the requested full quantum");
        require(exact ? result.steps == 1
                      : (!result.active && result.steps == 0 && output[0].identity == 999),
                "clock refusal consumes no frame or output");
    };
    verify(0., .03125F, true);
    verify(std::ldexp(1., 40), .03125F, true);
    verify(std::ldexp(1., 50), .25F, true);
    verify(std::ldexp(1., 50), .3F, false);
    verify(std::ldexp(1., 50), .2F, false);
    verify(1., std::ldexp(1.F, 100), false);
    verify(std::ldexp(1., 60), .03125F, false);
    std::cout << "continuation_clock_intervals=7\n";
}
} // namespace
int main() try {
    playback();
    brakingPipeline();
    refusals();
    callbacks();
    budgets();
    authority();
    clockIntervals();
    return 0;
} catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
}
