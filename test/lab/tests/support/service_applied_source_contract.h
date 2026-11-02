#pragma once

#include <rgn/engine/session/execution/service_completion.h>
#include <rgn/engine/session/navigation_service.h>
#include <rgn/motion/trajectory/motion_plan.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/coordination/navigation_reservations.h>
#include <rgn/test_lab/physics_world.h>

#include <cstddef>
#include <iostream>
#include <optional>
#include <utility>
#include <variant>

#include "../../src/physics/context.h"
#include "../../src/physics/world_attempt.h"
#include "ground_service_completion.h"
#include "ground_terminal_execution.h"
#include "ground_world_fixture.h"
#include "service_deferred_arrival_contract.h"
#include "service_tracking_stop_contract.h"
#include "world_inputs_contract.h"

namespace rgn::test_lab::test::service_applied_source {
using namespace physics_detail;
using ground::require;
using service_deferred_arrival::Frame;

enum class Mutation {
    none,
    sleeping,
    moveBack,
    extraStep,
    quota
};

inline void mutate(Frame& frame, Mutation mutation) {
    auto& world = frame.f.journey.world;
    const auto before = world.state();
    if (mutation == Mutation::sleeping)
        require(world.allowSleeping(true), "host changes the actual sleep permission");
    else if (mutation == Mutation::moveBack) {
        auto moved = std::move(world);
        world = std::move(moved);
    } else if (mutation == Mutation::extraStep) {
        const auto result = world.stepWithReceipt(
            {}, float(frame.f.journey.elapsed) * frame.interval, frame.interval);
        require(result.succeeded(), "host executes one additional real interval");
        frame.f.journey.previousVelocity = before.velocity;
        ++frame.f.journey.elapsed;
    }
    require(before.position == world.state().position && before.velocity == world.state().velocity,
            "actual mutation preserves the pose and derivatives, so values cannot prove lineage");
}

inline void unapplied(service_tracking_stop::Context& f) {
    const auto before = f.journey.world.state();
    const auto time = float(f.journey.elapsed) * f.journey.scenario.timeStep;
    PhysicsWorldAttempt attempt{
        f.journey.world, f.workers, f.memory, f.journey.work, 16384, 0, time};
    const auto used = f.journey.work.used();
    const auto first = attempt.observeAcknowledged(f.journey.world);
    const auto* missing = std::get_if<PhysicsBranchFailure>(&first);
    require(missing && *missing == PhysicsBranchFailure::unavailableSnapshot
                && f.journey.work.used() == used + 1 && !attempt.acknowledgedSource(),
            "unapplied capture is never an acknowledged actual observation");
    const auto refused = attempt.apply(f.journey.world,
                                       {},
                                       time,
                                       f.journey.scenario.timeStep,
                                       PhysicsApplicationPermission::denied);
    const auto* permission = std::get_if<PhysicsApplicationRefusal>(&refused);
    const auto last = attempt.observeAcknowledged(f.journey.world);
    missing = std::get_if<PhysicsBranchFailure>(&last);
    require(
        permission && *permission == PhysicsApplicationRefusal::permissionDenied && missing
            && *missing == PhysicsBranchFailure::unavailableSnapshot
            && f.journey.work.used() == used + 3 && sameInputState(before, f.journey.world.state()),
        "application refusal retains its cause, without a success observation or refunded work");
}

struct Observer {
    explicit Observer(Mutation selected) : mutation(selected) {}
    Mutation mutation;
    mutable std::optional<Vec3> start;
    mutable bool acknowledged{};
    void operator()(Frame& frame) const {
        if (!start)
            start = frame.source.position - frame.f.journey.offset;
        if (!frame.execution || frame.execution->phase() != ground::GroundTerminalPhase::completed)
            return;
        mutate(frame, mutation);
        const auto before = frame.f.journey.world.state();
        const auto work = frame.f.journey.work.used();
        const auto occupancy = frame.f.reservation->info();
        const auto invoke = [&] {
            return ground::acknowledgeGroundService({frame.f.session.service,
                                                     frame.completion,
                                                     {frame.attempt,
                                                      frame.f.journey.world,
                                                      frame.f.journey.offset,
                                                      frame.f.journey.control,
                                                      frame.interval}});
        };
        const auto result =
            mutation == Mutation::quota
                ? frame.f.journey.work.withReserved(frame.f.journey.work.remaining(), invoke)
                : invoke();
        if (mutation == Mutation::none) {
            const auto* native =
                std::get_if<engine_detail::ServiceMovementAcknowledgement>(&result);
            require(native && native->status == engine_detail::ServiceCompletionStatus::accepted
                        && native->output.state == NavigationServiceState::succeeded
                        && !native->output.movement.valid && !native->output.driven,
                    "current actual application closes the logical lifecycle once");
            acknowledged = true;
        } else {
            const auto* failure = std::get_if<PhysicsBranchFailure>(&result);
            const auto expected = mutation == Mutation::quota ? PhysicsBranchFailure::workLimit
                                                              : PhysicsBranchFailure::staleSource;
            require(
                failure && *failure == expected && bool(frame.completion)
                    && frame.f.session.service.status(frame.f.session.agent).state
                           == NavigationServiceState::followingPath,
                "mutated or unavailable actual source must refuse before Native acknowledgement");
        }
        const auto after = frame.f.reservation->info();
        require(sameInputState(before, frame.f.journey.world.state())
                    && after.seconds == occupancy.seconds && after.revision == occupancy.revision
                    && after.agents == occupancy.agents && after.points == occupancy.points,
                "observation and acknowledgement never reapply physics or renew occupancy");
        // Source observation is one explicitly charged operation, not a model evaluation.
        require(frame.f.journey.work.used() - work == (mutation == Mutation::quota ? 0U : 1U),
                "one source read charges its original cumulative ledger without refunds");
    }
};

inline std::size_t runCase(float scale, bool turn, Mutation mutation) {
    return service_deferred_arrival::withContext(
        scale, turn, [&](service_tracking_stop::Context& f) {
            if (mutation == Mutation::none)
                unapplied(f);
            const auto original = f.reservation->info();
            const auto started = f.journey.elapsed;
            const Observer first{mutation};
            const auto outward = service_deferred_arrival::execute(
                f, service_deferred_arrival::Mode::complete, false, first);
            require(outward.completed && first.start
                        && first.acknowledged == (mutation == Mutation::none)
                        && f.memory.used() == 0,
                    "first complete physical leg disposes the worker, never its work credits");
            const auto previousWork = f.journey.work.used();
            const auto previousRequest = f.session.service.status(f.session.agent).request;
            const auto current = f.journey.world.state().position - f.journey.offset;
            const auto requested =
                f.session.service.navigate(f.session.agent, current, *first.start);
            require(requested && *requested != previousRequest,
                    "host explicitly authorizes a new return intent after the typed outcome");
            const auto plan = f.session.service.motionPlan(f.session.agent);
            require(plan && plan->segmentCount() == 1 && plan->segment(0),
                    "fresh return owns its ordinary route and original public configuration");
            f.goal = plan->segment(0)->path().points.back().position;
            const Observer second{Mutation::none};
            const auto returning = service_deferred_arrival::execute(
                f, service_deferred_arrival::Mode::complete, false, second);
            const auto after = f.reservation->info();
            require(returning.completed && second.acknowledged && f.memory.used() == 0
                        && f.journey.work.used() > previousWork
                        && f.journey.elapsed - started < f.journey.scenario.maximumSteps
                        && after.revision == original.revision && after.agents == original.agents
                        && after.points == original.points,
                    "return completes within the original finite grant, cumulative work and "
                    "one-worker scope");
            std::cout << "service_applied_source_case scale=" << scale << " turn=" << turn
                      << " category=" << int(mutation) << " outward=" << outward.total()
                      << " returning=" << returning.total()
                      << " extra=" << (mutation == Mutation::extraStep ? 1 : 0)
                      << " work=" << f.journey.work.used() << '\n';
            return outward.total() + returning.total()
                   + (mutation == Mutation::extraStep ? 1U : 0U);
        });
}
inline void run() {
    std::cout << "service_applied_source_contract_begin\n";
    std::size_t cases{}, frames{};
    for (float scale : {.5F, 1.F, 2.F})
        for (bool turn : {false, true})
            for (auto mutation : {Mutation::sleeping,
                                  Mutation::none,
                                  Mutation::moveBack,
                                  Mutation::extraStep,
                                  Mutation::quota}) {
                frames += runCase(scale, turn, mutation);
                ++cases;
            }
    std::cout << "service_applied_source_contract cases=" << cases
              << " categories=5 journeys=60 source_refusals=24 completions=36 frames=" << frames
              << '\n';
}
} // namespace rgn::test_lab::test::service_applied_source
