#pragma once

#include <rgn/engine/session/execution/service_completion.h>
#include <rgn/engine/session/navigation_service.h>
#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/motion/trajectory/motion_plan.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/coordination/navigation_reservations.h>
#include <rgn/test_lab/physics_world.h>

#include <array>
#include <charconv>
#include <cstddef>
#include <cstring>
#include <iostream>
#include <memory>
#include <optional>
#include <system_error>
#include <utility>
#include <variant>

#include "../../src/physics/context.h"
#include "../../src/physics/world_attempt.h"
#include "ground_service_completion.h"
#include "ground_terminal_execution.h"
#include "ground_world_fixture.h"
#include "service_capture_contract.h"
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

namespace cohort {
using Context = service_tracking_stop::Context;
inline constexpr std::size_t memberCount = 3; // Explicit fixture cardinality, not a runtime limit.
struct Campaign {
    NavigationService service;
    std::array<Context*, memberCount> contexts{};
    std::array<Frame*, memberCount> frames{};
    std::array<Vec3, memberCount> starts{};
    float scale;
    bool turn;
    unsigned category;
    std::size_t steps{}, completions{}, reads{};
    Campaign(float selectedScale,
             bool selectedTurn,
             unsigned selected,
             const std::shared_ptr<RetainedMemoryBudget>& memory)
        : service({}, memory), scale(selectedScale), turn(selectedTurn), category(selected) {}
    std::size_t index(std::size_t order) const {
        return turn ? memberCount - 1 - order : order;
    }
    ground::GroundServiceCohortMember input(std::size_t order, bool perturb) const {
        auto& frame = *frames[index(order)];
        auto& receipt = perturb && category == 4 && order + 1 == memberCount
                            ? frames[index(0)]->completion
                            : frame.completion;
        return {receipt,
                {frame.attempt,
                 frame.f.journey.world,
                 frame.f.journey.offset,
                 frame.f.journey.control,
                 frame.interval}};
    }
    void mutateLast(bool perturb) {
        if (!perturb)
            return;
        auto& frame = *frames[index(memberCount - 1)];
        if (category == 1)
            require(frame.f.journey.world.allowSleeping(true),
                    "host explicitly changes the last actual source generation");
        else if (category == 3)
            require(bool(service.navigate(frame.f.session.agent,
                                          frame.f.journey.world.state().position
                                              - frame.f.journey.offset,
                                          starts[index(memberCount - 1)])),
                    "host replaces only the last native request before group admission");
    }
    void checkResult(const ground::GroundServiceCohortResult& result, bool perturb) const {
        const auto* source = std::get_if<ground::GroundServiceCohortSourceRefusal>(&result);
        const auto* native = std::get_if<engine_detail::ServiceCompletionBatchResult>(&result);
        if (perturb && (category == 1 || category == 2)) {
            require(
                source && source->member == memberCount - 1
                    && source->cause
                           == (category == 1 ? PhysicsBranchFailure::staleSource
                                             : PhysicsBranchFailure::workLimit),
                "last physical refusal retains original cause and input index before any claim");
        } else if (perturb && category == 3)
            require(native
                        && native->status
                               == engine_detail::ServiceCompletionBatchStatus::memberRefused
                        && native->cause == engine_detail::ServiceCompletionStatus::stalePublication
                        && native->claimed,
                    "all physical reads precede the common native stale-publication refusal");
        else if (perturb && category == 4)
            require(native
                        && native->status
                               == engine_detail::ServiceCompletionBatchStatus::duplicateAgent
                        && !native->claimed,
                    "duplicate logical identity refuses before taking any claim");
        else
            require(native
                        && native->status == engine_detail::ServiceCompletionBatchStatus::accepted
                        && native->claimed,
                    "every actual member admits before collective completion");
    }
    void admit(bool perturb) {
        mutateLast(perturb);
        std::array<PhysicsState, memberCount> physical;
        std::array<NavigationServiceOutput, memberCount> before;
        std::array<std::size_t, memberCount> work{}, elapsed{};
        std::array<engine_detail::ServiceMovementAcknowledgement, memberCount> outputs;
        for (std::size_t i = 0; i < memberCount; ++i) {
            auto& f = *contexts[i];
            physical[i] = f.journey.world.state();
            before[i] = service.status(f.session.agent);
            work[i] = f.journey.work.used();
            elapsed[i] = f.journey.elapsed;
            outputs[i].output.message = "unpublished cohort";
        }
        const auto members = [&]<std::size_t... I>(std::index_sequence<I...>) {
            return std::array{input(I, perturb)...};
        }(std::make_index_sequence<memberCount>{});
        const auto invoke = [&] {
            return ground::acknowledgeGroundServices(service, members, outputs);
        };
        auto& lastWork = contexts[index(memberCount - 1)]->journey.work;
        const auto result = perturb && category == 2
                                ? lastWork.withReserved(lastWork.remaining(), invoke)
                                : invoke();
        checkResult(result, perturb);
        const bool accepted = !perturb || category == 0;
        const bool consumed = accepted || (perturb && category == 3);
        for (std::size_t i = 0; i < memberCount; ++i) {
            auto& f = *contexts[i];
            const auto after = service.status(f.session.agent);
            const auto charge = perturb && category == 2 && i == index(memberCount - 1) ? 0U : 1U;
            require(
                f.journey.work.used() == work[i] + charge && f.journey.elapsed == elapsed[i]
                    && sameInputState(physical[i], f.journey.world.state()),
                "read/admission never reapplies a body, advances a clock or refunds earlier work");
            reads += charge;
            require(
                bool(frames[i]->completion) != consumed,
                "physical refusal preserves claims; native claimed refusal consumes the whole set");
            require(after.request == before[i].request
                        && after.destination == before[i].destination,
                    "admission preserves every host-selected intent identity");
            if (accepted) {
                const auto& output = outputs[turn ? memberCount - 1 - i : i];
                require(after.state == NavigationServiceState::succeeded
                            && output.status == engine_detail::ServiceCompletionStatus::accepted
                            && output.output.request == after.request
                            && output.output.state == after.state && !output.output.movement.valid
                            && !output.output.driven,
                        "collective closure publishes ordered logical facts, never a second body "
                        "command");
                ++completions;
            } else
                require(
                    after.state == before[i].state
                        && outputs[i].status == engine_detail::ServiceCompletionStatus::unavailable
                        && outputs[i].output.message == "unpublished cohort",
                    "last member refusal leaves every logical state and caller output unpublished");
        }
    }
    void execute(std::size_t member, bool perturb) {
        if (member == memberCount) {
            admit(perturb);
            return;
        }
        auto& f = *contexts[member];
        const auto counts = service_deferred_arrival::execute(
            f, service_deferred_arrival::Mode::complete, false, [&](Frame& frame) {
                if (!frame.execution
                    || frame.execution->phase() != ground::GroundTerminalPhase::completed)
                    return;
                frames[member] = &frame;
                execute(member + 1, perturb);
                frames[member] = nullptr;
            });
        require(counts.completed && f.memory.used() == 0,
                "complete physical leg disposes its own attempt and worker without resetting work");
        steps += counts.total();
    }
    void returnIntents() {
        for (std::size_t i = 0; i < memberCount; ++i) {
            auto& f = *contexts[i];
            const auto old = service.status(f.session.agent).request;
            const auto request = service.navigate(
                f.session.agent, f.journey.world.state().position - f.journey.offset, starts[i]);
            require(request && *request != old,
                    "host explicitly authorizes each return after the group outcome");
            const auto plan = service.motionPlan(f.session.agent);
            require(plan && plan->segmentCount() == 1 && plan->segment(0),
                    "new return retains its ordinary route");
            f.goal = plan->segment(0)->path().points.back().position;
        }
    }
    void withMembers(std::size_t member) {
        if (member == memberCount) {
            execute(0, true);
            returnIntents();
            execute(0, false);
            return;
        }
        service_deferred_arrival::withScopedContext(
            scale, turn, service_capture::BorrowedSessionScope{service}, [&](Context& f) {
                contexts[member] = &f;
                starts[member] = f.journey.world.state().position - f.journey.offset;
                withMembers(member + 1);
                require(f.journey.elapsed < f.journey.scenario.maximumSteps,
                        "both real legs fit the original finite grant and deadline");
                contexts[member] = nullptr;
            });
    }
};
inline void runCase(float scale, bool turn, unsigned category) {
    auto memory = std::make_shared<RetainedMemoryBudget>(8 * 1024 * 1024);
    {
        Campaign campaign{scale, turn, category, memory};
        campaign.withMembers(0);
        require(campaign.completions == (category == 0 ? 6U : 3U)
                    && campaign.reads == (category == 2 ? 5U : 6U),
                "both observed group outcomes retain their exact completion and read counts");
        std::cout << "physical_cohort_case scale=" << scale << " turn=" << turn
                  << " category=" << category << " completions=" << campaign.completions
                  << " reads=" << campaign.reads << " physical_legs=6 steps=" << campaign.steps
                  << '\n';
    }
    require(memory->used() == 0,
            "shared Service workspace and retained bytes release at the owning scope");
}
inline int runCLI(const char* argument) {
    unsigned category{};
    const auto* end = argument + std::strlen(argument);
    const auto parsed = std::from_chars(argument, end, category);
    require(parsed.ec == std::errc{} && parsed.ptr == end && category < 5,
            "complete supported physical cohort fixture identity required");
    std::cout << "physical_cohort_contract_begin category=" << category << '\n';
    for (float scale : {.5F, 1.F, 2.F})
        for (bool turn : {false, true})
            runCase(scale, turn, category);
    std::cout << "physical_cohort_contract cases=6 category=" << category << '\n';
    return 0;
}
} // namespace cohort

} // namespace rgn::test_lab::test::service_applied_source
