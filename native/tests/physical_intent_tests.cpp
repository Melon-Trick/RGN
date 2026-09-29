#include <array>
#include <atomic>
#include <cstddef>
#include <exception>
#include <iostream>
#include <memory>
#include <utility>

#include "beyond_the_stars/motion/avoidance/intents/motion_intent_runtime.h"
#include "beyond_the_stars/motion/avoidance/physical_avoidance_intents.h"
#include "beyond_the_stars/navigation/foundation/memory/retained_memory_budget.h"
#include "physical_intent_fixture.h"
using namespace physical_intent_test;
namespace {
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
void terminalMutationRefusesReuse() {
    for (int mutation = 0; mutation < 5; ++mutation) {
        Fixture f;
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
        const auto commits = f.runtime.commits;
        const auto result = admission.step(f.runtime, f.sources, {});
        require(result.admission != AvoidanceAdmission::retainedForecast,
                "terminal reuse rejects early cursor, shifted center, nonzero intention/velocity "
                "or impossible release");
        if (mutation >= 2)
            require(f.runtime.commits == commits,
                    "invalid physical substitution publishes nothing");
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
} // namespace
int main() {
    try {
        retainedAndInvalidated();
        terminalReuseAndRemapping();
        terminalMutationRefusesReuse();
        overwrittenCandidateExceptionIsAtomic();
        atomicRefusals();
        stationaryConflictAndCapability();
        optionalBudgetAndPacing();
        cancellationAtPublicationBoundary();
        std::cout << "Physical retained intent contracts passed\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
