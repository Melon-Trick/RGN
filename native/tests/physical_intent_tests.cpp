#include <rgn/motion/avoidance/intents/intent_preparation.h>
#include <rgn/motion/constraints/axial_body_projection.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/velocity_envelope.h>
#include <rgn/motion/control/velocity_intent.h>
#include <rgn/motion/trajectory/motion_plan.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/core/navigation_pathing_types.h>

#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <iostream>
#include <memory>
#include <memory_resource>
#include <utility>

#include "physical_arrival_tests.h"
#include "physical_detour_tests.h"
#include "physical_intent_fixture.h"
#include "physical_stationary_intent_tests.h"
#include "rgn/framework/memory/retained_memory_budget.h"
#include "rgn/motion/avoidance/intents/intent_forecast_collision.h"
#include "rgn/motion/avoidance/intents/motion_intent_cache.h"
#include "rgn/motion/avoidance/intents/motion_intent_runtime.h"
#include "rgn/motion/avoidance/physical_avoidance_intents.h"
using namespace physical_intent_test;

namespace {
void partialRequestedChangesRequireForecast() {
    constexpr std::array axes{Vec3{1, 0, 0},
                              Vec3{-1, 0, 0},
                              Vec3{0, 1, 0},
                              Vec3{0, -1, 0},
                              Vec3{0, 0, 1},
                              Vec3{0, 0, -1}};
    for (auto algorithm :
         {AvoidanceForecastAlgorithm::destination, AvoidanceForecastAlgorithm::stopping})
        for (auto axis : axes)
            for (float scale : {.125F, .25F, .5F})
                for (bool orthogonal : {false, true})
                    for (bool moving : {false, true})
                        for (float response : {.5F, 1.F, 1.5F}) {
                            Fixture f;
                            const float amount = f.runtime.agents[0].preferred.length() * scale;
                            const auto previous = moving ? axis * (-amount * .5F) : Vec3{};
                            const auto preferred = previous + axis * amount;
                            f.runtime.agents[0].state.velocity = previous;
                            const auto side = axis.z == 0 ? Vec3{0, 0, 1} : Vec3{1, 0, 0};
                            const auto selected = previous + axis * (amount * response)
                                                  + side * (orthogonal ? amount * .5F : 0.F);
                            f.runtime.agents[0].preferred = preferred;
                            f.runtime.reactiveCommands = std::array{selected, Vec3{}};
                            AvoidanceIntentSettings settings;
                            settings.forecastAlgorithm = algorithm;
                            MotionIntentAdmission admission;
                            const auto result = admission.step(f.runtime, f.sources, settings);
                            if (response < 1)
                                require(result.admission == AvoidanceAdmission::forecast
                                            && result.status == AvoidanceIntentStatus::success
                                            && f.runtime.agents[0].state.velocity == preferred,
                                        "partial positive response needs a complete forecast");
                            else
                                require(
                                    result.admission == AvoidanceAdmission::reactive
                                        && result.status == AvoidanceIntentStatus::notRequested
                                        && f.runtime.agents[0].state.velocity == selected,
                                    "full response with orthogonal correction remains ordinary");
                            require(f.runtime.commits == 1, "one recertified publication per step");
                        }
}
void correctedCommandsRetainControllerContinuation() {
    struct Axes {
        Vec3 forward, side, up;
    };
    constexpr std::array axes{Axes{{1, 0, 0}, {0, 1, 0}, {0, 0, 1}},
                              Axes{{0, 1, 0}, {0, 0, 1}, {1, 0, 0}},
                              Axes{{0, 0, 1}, {1, 0, 0}, {0, 1, 0}}};
    for (const auto& basis : axes)
        for (const float scale : {.1F, 1.F, 10.F})
            for (const auto algorithm :
                 {AvoidanceForecastAlgorithm::destination, AvoidanceForecastAlgorithm::stopping}) {
                Fixture f;
                f.profile.radius *= scale;
                f.profile.height *= scale;
                f.profile.maximumSpeed *= scale;
                f.profile.maximumAcceleration *= scale;
                f.profile.maximumDeceleration *= scale;
                f.profile.maximumJerk *= scale;
                MovementControllerSettings controller;
                controller.waypointTolerance *= scale;
                controller.arrivalTolerance *= scale;
                controller.lookAheadDistance *= scale;
                controller.slowdownDistance *= scale;
                controller.progress.minimumProgressDistance *= scale;
                f.controller = MovementController(f.profile, controller);
                auto routeSupport = std::make_shared<Support>();
                routeSupport->slabNormal = basis.side;
                routeSupport->slabHalfWidth = .01F * scale;
                Path path;
                path.points = {{{0, 0, 0}}, {basis.forward * (3 * scale)}};
                require(f.controller.setMotionPlan(
                            MotionPlan::buildConstrained(path, routeSupport, f.profile.radius)),
                        "route corridor is narrower than the physical host support");
                auto& actor = f.runtime.agents[0];
                actor.profile = intentKinematicProfile(f.profile);
                actor.effectiveMaximumSpeed = f.profile.maximumSpeed;
                actor.radius = actor.clearanceRadius = f.profile.radius;
                actor.state.velocity = basis.forward * scale;
                actor.state.forward = basis.forward;
                actor.state.up = basis.up;
                MotionIntentAdmission admission;
                AvoidanceIntentSettings settings;
                settings.forecastAlgorithm = algorithm;
                bool arrived{};
                for (std::size_t tick = 0; tick < 600; ++tick) {
                    const auto command = f.controller.update(actor.state, f.runtime.timeStep());
                    require(command.valid, "the next live controller command remains executable");
                    actor.preferred = command.desiredVelocity;
                    const auto requested = actor.preferred - actor.state.velocity;
                    // This admissible correction still advances along the requested acceleration.
                    // Repeating it drifts outside the controller corridor without leaving terrain.
                    const auto correction =
                        requested * .5F + basis.side * (requested.length() * .5F);
                    auto selected =
                        motion_detail::shapeVelocityIntent(f.profile,
                                                           actor.state,
                                                           actor.state.velocity + correction,
                                                           f.runtime.timeStep(),
                                                           0,
                                                           true,
                                                           false);
                    require(motion_detail::enforceVelocityEnvelope(
                                f.profile, actor.state, f.runtime.timeStep(), selected),
                            "the oblique reactive correction respects physical limits");
                    f.runtime.reactiveCommands = std::array{selected.desiredVelocity, Vec3{}};
                    const auto result = admission.step(f.runtime, f.sources, settings);
                    require(result.applied(), "a certified continuation is published");
                    require(routeSupport->contains(actor.state.position),
                            "forward reactive corrections preserve the executable route corridor");
                    if (command.reachedPathEnd && actor.state.velocity == Vec3{}
                        && actor.state.acceleration == Vec3{}) {
                        arrived = true;
                        break;
                    }
                }
                require(arrived, "the corrected physical route reaches terminal rest");
            }
}

void retainedAndInvalidated() {
    Fixture f;
    auto budget = std::make_shared<RetainedMemoryBudget>(2U * 1024U * 1024U);
    AvoidanceIntentSettings settings;
    settings.execution.memoryBudget = budget;
    {
        MotionIntentAdmission admission;
        const auto first = admission.step(f.runtime, f.sources, settings);
        require(first.admission == AvoidanceAdmission::forecast && first.forecastSteps > 1
                    && first.retainedBytes > 0,
                "full real controller forecast admitted through exact terminal rest");
        require(budget->used() > 0 && f.runtime.commits == 1,
                "forecast storage admitted and atomic publication");
        f.prefer();
        const auto hit = admission.step(f.runtime, f.sources, settings);
        require(hit.admission == AvoidanceAdmission::retainedForecast && hit.forecastSteps == 0,
                "matching next command consumes retained physical states");
        f.prefer();
        ++f.support->revision;
        const auto position = f.runtime.agents[0].state.position;
        const auto stale = admission.step(f.runtime, f.sources, settings);
        require(stale.status == AvoidanceIntentStatus::stale && !stale.applied()
                    && f.runtime.agents[0].state.position == position && budget->used() == 0,
                "terrain revision invalidates cache before publishing and releases ledger");
    }
    require(budget->used() == 0, "all cache storage released");
}
void terminalReuseAndRemapping() {
    Fixture f;
    f.runtime.count = 2;
    f.runtime.agents[1] = f.runtime.agents[0];
    f.runtime.agents[1].index = 1;
    f.runtime.agents[1].state.position = {20, 0, 0};
    f.runtime.agents[1].preferred = {};
    std::array<AvoidanceMotionIntent, 2> sources{{f.sources[0], {2, nullptr, 1}}};
    MotionIntentAdmission admission;
    require(admission.step(f.runtime, sources, {}).admission == AvoidanceAdmission::forecast,
            "terminal test full forecast");
    f.prefer();
    f.runtime.agents[0].index = 1;
    f.runtime.agents[1].index = 0;
    require(admission.step(f.runtime, sources, {}).admission
                == AvoidanceAdmission::retainedForecast,
            "backend permutation does not change physical occupancy");
    for (std::size_t i = 0; i < 2000; ++i) {
        f.prefer();
        const auto result = admission.step(f.runtime, sources, {});
        require(result.admission == AvoidanceAdmission::retainedForecast,
                "whole physical trajectory remains retained");
        const auto& state = f.runtime.agents[0].state;
        if (state.velocity == Vec3{} && state.acceleration == Vec3{})
            break;
        require(i != 1999, "terminal rest reached");
    }
    auto& actor = f.runtime.agents[0];
    actor.preferred = {};
    actor.effectiveMaximumSpeed = 0;
    f.runtime.identities[0] = 17;
    sources[0] = {17, nullptr, 9};
    require(admission.step(f.runtime, sources, {}).admission
                == AvoidanceAdmission::retainedForecast,
            "replacement stationary identity retains exact terminal sphere");
    actor.radius += .01F;
    require(admission.step(f.runtime, sources, {}).admission
                != AvoidanceAdmission::retainedForecast,
            "larger stationary body invalidates prior collision proof");
}
void mutateTerminalEnvelope(IntentObservation& actor, int mutation) {
    if (mutation == 5)
        actor.axialProjection.reset();
    if (mutation == 6)
        actor.axialProjection->radius = .2F;
    if (mutation == 7)
        actor.axialProjection->axis = 1;
}
void terminalMutationRefusesReuse() {
    for (int mutation = 0; mutation < 8; ++mutation) {
        Fixture f;
        if (mutation >= 5)
            f.runtime.agents[0].axialProjection = motion_detail::AxialBodyProjection{2, .1F};
        MotionIntentAdmission admission;
        require(admission.step(f.runtime, f.sources, {}).admission == AvoidanceAdmission::forecast,
                "mutation test initial forecast");
        if (mutation != 0)
            for (std::size_t i = 0; i < 2000; ++i) {
                f.prefer();
                require(admission.step(f.runtime, f.sources, {}).admission
                            == AvoidanceAdmission::retainedForecast,
                        "mutation test retained progress");
                const auto& state = f.runtime.agents[0].state;
                if (state.velocity == Vec3{} && state.acceleration == Vec3{})
                    break;
                require(i != 1999, "mutation test terminal reached");
            }
        auto& actor = f.runtime.agents[0];
        actor.preferred = {};
        actor.effectiveMaximumSpeed = 0;
        f.runtime.identities[0] = 17;
        f.sources[0] = {17, nullptr, 9};
        if (mutation == 1)
            actor.state.position.x += .01F;
        if (mutation == 2)
            actor.preferred.x = .01F;
        if (mutation == 3)
            actor.state.velocity.x = .01F;
        if (mutation == 4) {
            actor.state.acceleration.x = 100;
            f.sources[0].controller = &f.controller;
        }
        mutateTerminalEnvelope(actor, mutation);
        const auto commits = f.runtime.commits;
        const auto result = admission.step(f.runtime, f.sources, {});
        require(result.admission != AvoidanceAdmission::retainedForecast,
                "terminal reuse rejects early cursor, shifted center, nonzero intention/velocity "
                "or impossible release/body-envelope substitution");
        if (mutation >= 2 && mutation <= 4)
            require(f.runtime.commits == commits,
                    "invalid physical substitution publishes nothing");
    }
}
void invalidBodyEnvelopePublishesNothing() {
    for (const auto envelope : {motion_detail::AxialBodyProjection{3, .1F},
                               motion_detail::AxialBodyProjection{2, -.1F},
                               motion_detail::AxialBodyProjection{2, .3F}}) {
        Fixture f;
        f.runtime.agents[0].axialProjection = envelope;
        MotionIntentAdmission admission;
        const auto result = admission.step(f.runtime, f.sources, {});
        require(result.status == AvoidanceIntentStatus::invalidInput && !result.applied()
                    && f.runtime.commits == 0,
                "invalid or noncontained projection metadata cannot publish movement");
    }
}
void overwrittenCandidateExceptionIsAtomic() {
    for (int kind = 1; kind <= 3; ++kind) {
        for (const bool retained : {false, true}) {
            Fixture f;
            MotionIntentAdmission admission;
            if (retained) {
                require(admission.step(f.runtime, f.sources, {}).admission
                            == AvoidanceAdmission::forecast,
                        "exception fixture retained forecast");
                f.prefer();
            }
            const auto original = f.runtime.agents[0].state;
            const auto commits = f.runtime.commits;
            f.runtime.publicationException = kind;
            const auto result = admission.step(f.runtime, f.sources, {});
            require(!result.applied() && f.runtime.commits == commits
                        && f.runtime.agents[0].state.position == original.position
                        && f.runtime.agents[0].state.velocity == original.velocity
                        && f.runtime.agents[0].state.acceleration == original.acceleration,
                    "partial forecast certificate exception must never publish overwritten "
                    "reactive candidate");
            require(result.status
                        == (kind == 3 ? AvoidanceIntentStatus::invalidInput
                                      : AvoidanceIntentStatus::budgetExhausted),
                    "host exception keeps typed failure diagnostic");
        }
    }
}
void atomicRefusals() {
    Fixture f;
    f.runtime.reactiveAccepted = false;
    MotionIntentAdmission admission;
    AvoidanceIntentSettings settings;
    const auto original = f.runtime.agents[0].state.position;
    settings.maximumBytes = 1;
    require(admission.step(f.runtime, f.sources, settings).status
                == AvoidanceIntentStatus::budgetExhausted,
            "admission refuses before scratch allocation");
    settings = {};
    settings.maximumForecastSteps = 2;
    const auto shortHorizon = admission.step(f.runtime, f.sources, settings);
    require(shortHorizon.status == AvoidanceIntentStatus::budgetExhausted
                && !shortHorizon.applied(),
            "incomplete horizon cannot be extrapolated to rest and no certified reactive candidate "
            "exists");
    settings = {};
    settings.execution.cancellationFlag = std::make_shared<const std::atomic_bool>(true);
    require(admission.step(f.runtime, f.sources, settings).status
                == AvoidanceIntentStatus::interrupted,
            "cancellation refuses before publication");
    settings = {};
    f.runtime.rejectPublication = true;
    require(admission.step(f.runtime, f.sources, settings).status
                == AvoidanceIntentStatus::physicalRejected,
            "forecast cannot override collective actual-step rejection");
    require(f.runtime.commits == 0 && f.runtime.agents[0].state.position == original,
            "all rejected transactions are atomic");
}
void optionalBudgetAndPacing() {
    Fixture f;
    MotionIntentAdmission admission;
    AvoidanceIntentSettings settings;
    settings.steps(2).retry(3);
    const auto first = admission.step(f.runtime, f.sources, settings);
    require(first.status == AvoidanceIntentStatus::budgetExhausted
                && first.admission == AvoidanceAdmission::reactive && first.forecastSteps > 0,
            "optional incomplete forecast preserves independently certified reactive publication");
    const auto paced = admission.step(f.runtime, f.sources, settings);
    require(paced.status == AvoidanceIntentStatus::budgetExhausted && paced.reusedRefusal
                && paced.forecastSteps == 0 && paced.pairChecks == 0 && paced.applied(),
            "paced refusal has no new forecast work and remains explicitly reactive");
    ++f.sources[0].revision;
    const auto changed = admission.step(f.runtime, f.sources, settings);
    require(!changed.reusedRefusal && changed.forecastSteps > 0,
            "changed intent retries immediately");
    f.runtime.reactiveAccepted = false;
    const auto refused = admission.step(f.runtime, f.sources, settings);
    require(!refused.reusedRefusal && refused.forecastSteps > 0 && !refused.applied(),
            "reactive refusal bypasses pacing without publishing an unsafe step");
    f.runtime.reactiveAccepted = true;
    settings.memory(1);
    const auto memory = admission.step(f.runtime, f.sources, settings);
    require(memory.status == AvoidanceIntentStatus::budgetExhausted && memory.applied()
                && memory.forecastSteps == 0 && memory.retainedBytes == 0,
            "forecast allocation refusal preserves prepared no-allocation reactive step");
    settings.execution.cancellationFlag = std::make_shared<const std::atomic_bool>(true);
    const auto cancelled = admission.step(f.runtime, f.sources, settings);
    require(cancelled.status == AvoidanceIntentStatus::interrupted && !cancelled.applied(),
            "cancellation takes precedence over optional budget fallback");
}
void cancellationAtPublicationBoundary() {
    Fixture f;
    MotionIntentAdmission admission;
    AvoidanceIntentSettings settings;
    auto flag = std::make_shared<std::atomic_bool>(false);
    settings.execution.cancellationFlag = flag;
    f.runtime.cancelDuringCertificate = std::move(flag);
    const auto result = admission.step(f.runtime, f.sources, settings);
    require(result.status == AvoidanceIntentStatus::interrupted && !result.applied()
                && f.runtime.commits == 0 && f.runtime.agents[0].state.position == Vec3{},
            "cancellation inside the final physical certificate precedes atomic publication");
}
void stationaryConflictAndCapability() {
    Fixture f;
    f.runtime.count = 2;
    f.runtime.agents[1] = f.runtime.agents[0];
    f.runtime.agents[1].index = 1;
    f.runtime.agents[1].state.position = {1.5F, 0, 0};
    f.runtime.agents[1].preferred = {};
    std::array<AvoidanceMotionIntent, 2> sources{{f.sources[0], {2, nullptr, 1}}};
    MotionIntentAdmission admission;
    const auto conflict = admission.step(f.runtime, sources, {});
    require(conflict.status == AvoidanceIntentStatus::conflict
                && conflict.admission == AvoidanceAdmission::reactive && conflict.pairChecks > 0
                && conflict.conflictSeconds > 0,
            "stationary participant occupies whole common horizon; explicit reactive composition "
            "preserves failed forecast diagnostic");
    f.runtime.agents[1].state.velocity = {.1F, 0, 0};
    const auto unsupported = admission.step(f.runtime, sources, {});
    require(unsupported.status == AvoidanceIntentStatus::unsupportedCapability
                && !unsupported.applied(),
            "moving participant without a retained intent is not silently assumed stopped");
}
void conflictPrecedesUnrelatedForecastWork() {
    Fixture f;
    AvoidanceIntentSettings settings;
    settings.steps(2);
    MotionIntentCache cache(settings, f.runtime.timeStep());
    cache.actors.reserve(3);
    for (std::uint64_t id = 1; id <= 3; ++id) {
        auto& actor = cache.actors.emplace_back(&cache.resource);
        actor.id = id;
        actor.observation = f.runtime.agents[0];
    }
    cache.actors[0].observation.preferred = {};
    cache.actors[1].observation.preferred = {};
    cache.actors[1].observation.state.position = {.1F, 0, 0};
    std::array<AvoidanceMotionIntent, 3> sources{
        {{1, nullptr, 1}, {2, nullptr, 1}, {3, &f.controller, 1}}};
    const auto result = forecastIntents(cache, sources, settings);
    require(result.status == AvoidanceIntentStatus::conflict && result.agent == 2
                && result.otherAgent == 1 && result.conflictSeconds == 0
                && result.forecastSteps == 0 && result.pairChecks == 1,
            "known pair conflict precedes unrelated exhausted forecast work");
}
void stoppingRecovery() {
    Fixture f;
    f.runtime.count = 2;
    f.runtime.agents[1] = f.runtime.agents[0];
    f.runtime.agents[1].index = 1;
    f.runtime.agents[1].state.position = {1.5F, 0, 0};
    f.runtime.agents[1].preferred = {};
    std::array<AvoidanceMotionIntent, 2> sources{{f.sources[0], {2, nullptr, 1}}};
    AvoidanceIntentSettings settings;
    settings.forecast(AvoidanceForecastAlgorithm::stopping);
    MotionIntentAdmission admission;
    const auto result = admission.step(f.runtime, sources, settings);
    require(result.status == AvoidanceIntentStatus::success && result.applied()
                && result.forecastStatus == PathStatus::success && !result.agent
                && !result.otherAgent && result.conflictSeconds == 0
                && result.forecastSteps <= settings.maximumForecastSteps
                && result.pairChecks <= settings.maximumPairChecks,
            "stopping admits a certified approach even when the destination route is occupied");
    f.prefer();
    settings.forecast(AvoidanceForecastAlgorithm::destination);
    const auto changed = admission.step(f.runtime, sources, settings);
    require(changed.admission != AvoidanceAdmission::retainedForecast
                && changed.status == AvoidanceIntentStatus::conflict,
            "switching algorithms invalidates the stopping cache and restores full route checking");
    // Deliberately exercise a host-supplied unsupported identity.
    // NOLINTNEXTLINE(clang-analyzer-optin.core.EnumCastOutOfRange)
    settings.forecast(static_cast<AvoidanceForecastAlgorithm>(99));
    const auto commits = f.runtime.commits;
    require(admission.step(f.runtime, sources, settings).status
                    == AvoidanceIntentStatus::unsupportedCapability
                && f.runtime.commits == commits,
            "unknown forecast strategy is refused before publication");
}
void stoppingQuotas() {
    for (const auto steps : {1U, 2U, 3U}) {
        Fixture f;
        f.runtime.reactiveAccepted = false;
        AvoidanceIntentSettings settings;
        settings.forecast(AvoidanceForecastAlgorithm::stopping).steps(steps);
        MotionIntentAdmission admission;
        const auto result = admission.step(f.runtime, f.sources, settings);
        require(result.forecastSteps <= steps, "stopping proposals share a hard step bound");
        if (steps == 1)
            require(!result.applied() && result.status == AvoidanceIntentStatus::budgetExhausted,
                    "an uncertified baseline cannot be published");
        else
            require(result.status == AvoidanceIntentStatus::success && result.applied()
                        && f.runtime.agents[0].state.position == Vec3{},
                    "exhausted optional proposals retain a complete certified stop");
    }
}
void stoppingAllocationFallback() {
    std::size_t refused{};
    for (std::size_t bytes = 256; bytes <= 8192; bytes += 64) {
        Fixture f;
        MotionIntentAdmission admission;
        AvoidanceIntentSettings settings;
        settings.forecast(AvoidanceForecastAlgorithm::stopping).memory(bytes);
        auto captured = admission.begin(f.runtime, f.sources, settings, false);
        if (!captured.work)
            continue;
        executeIntentPreparation(*captured.work);
        if (captured.work->diagnostic()->status != AvoidanceIntentStatus::budgetExhausted)
            continue;
        ++refused;
        const auto result = admission.finish(*captured.work, f.runtime, f.sources, settings);
        require(result.status == AvoidanceIntentStatus::budgetExhausted && result.applied()
                    && result.admission == AvoidanceAdmission::reactive && f.runtime.commits == 1,
                "an allocation-refused stopping forecast preserves the original observation and "
                "certified reactive fallback");
    }
    require(refused > 0, "memory sweep must exercise refused stopping rollouts");
}
void forecastSeparationReserve() {
    IntentForecast first(std::pmr::get_default_resource()),
        second(std::pmr::get_default_resource());
    first.observation.radius = second.observation.radius = .3F;
    first.points = {{{20, 0, 0}, 0}};
    second.points = {{{20, .600001F, 0}, 0}};
    sealIntentBounds(first);
    sealIntentBounds(second);
    AvoidanceIntentResult result;
    require(!certifyIntentPair(first, second, .1F, {}, result),
            "forecast leaves the same world-coordinate roundoff reserve as the physical audit");
    second.points.front().position.y = 10;
    sealIntentBounds(second);
    result = {};
    require(certifyIntentPair(first, second, .1F, {}, result) && result.pairChecks == 1,
            "disjoint sealed bounds consume exactly one pair check");
    AvoidanceIntentSettings settings;
    settings.execution.cancellationFlag = std::make_shared<const std::atomic_bool>(true);
    require(!certifyIntentPair(first, second, .1F, settings, result)
                && result.status == AvoidanceIntentStatus::interrupted && result.pairChecks == 1,
            "broad phase respects cancellation before consuming a comparison");
}
void terminalPairCertificate() {
    IntentForecast early(std::pmr::get_default_resource());
    IntentForecast late(std::pmr::get_default_resource());
    early.id = 1;
    late.id = 2;
    early.observation.radius = late.observation.radius = .2F;
    early.points = {{{0, 0, 0}, 0}, {{3, 0, 0}, 1}};
    late.points = {{{5, 0, 0}, 0}, {{3, 0, 0}, 4}};
    for (const bool reverse : {false, true}) {
        AvoidanceIntentResult result;
        require(!certifyIntentPair(reverse ? late : early, reverse ? early : late, .1F, {}, result)
                    && result.status == AvoidanceIntentStatus::conflict
                    && result.conflictSeconds > 3.19 && result.conflictSeconds < 3.21,
                "late arrival collides with early terminal rest in either actor order");
    }
    late.points.back().position = {4, 0, 0};
    AvoidanceIntentResult clear;
    require(certifyIntentPair(early, late, .1F, {}, clear) && clear.pairChecks == 3,
            "unequal horizons share one terminal hold without extending retained storage");
    require(early.points.size() == 2 && late.points.size() == 2,
            "pair certificate does not mutate cached paths");
    AvoidanceIntentSettings settings;
    settings.maximumPairChecks = 1;
    AvoidanceIntentResult budget;
    require(!certifyIntentPair(early, late, .1F, settings, budget)
                && budget.status == AvoidanceIntentStatus::budgetExhausted
                && budget.pairChecks == 1,
            "terminal occupancy consumes the shared exact pair budget");
    settings.execution.cancellationFlag = std::make_shared<const std::atomic_bool>(true);
    require(!certifyIntentPair(early, late, .1F, settings, budget)
                && budget.status == AvoidanceIntentStatus::interrupted && budget.pairChecks == 1,
            "interruption precedes an exhausted pair budget");
}
} // namespace
int main() {
    try {
        partialRequestedChangesRequireForecast();
        physicalStationaryIntentContracts();
        correctedCommandsRetainControllerContinuation();
        physicalArrivalContracts();
        physicalDetourContracts();
        stoppingRecovery();
        stoppingQuotas();
        stoppingAllocationFallback();
        forecastSeparationReserve();
        retainedAndInvalidated();
        terminalReuseAndRemapping();
        terminalMutationRefusesReuse();
        invalidBodyEnvelopePublishesNothing();
        overwrittenCandidateExceptionIsAtomic();
        atomicRefusals();
        stationaryConflictAndCapability();
        conflictPrecedesUnrelatedForecastWork();
        terminalPairCertificate();
        optionalBudgetAndPacing();
        cancellationAtPublicationBoundary();
        std::cout << "Physical retained intent contracts passed\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
