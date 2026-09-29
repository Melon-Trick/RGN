#include <beyond_the_stars/motion/agent/agent_profile.h>
#include <beyond_the_stars/motion/avoidance/avoidance_motion.h>
#include <beyond_the_stars/motion/avoidance/intents/motion_intent_cache.h>
#include <beyond_the_stars/motion/avoidance/intents/motion_intent_runtime.h>
#include <beyond_the_stars/motion/avoidance/physical_avoidance_intents.h>
#include <beyond_the_stars/motion/constraints/kinematic_velocity_bounds.h>
#include <beyond_the_stars/motion/control/kinematic_position.h>
#include <beyond_the_stars/motion/control/movement_controller.h>
#include <beyond_the_stars/motion/trajectory/motion_plan.h>
#include <beyond_the_stars/navigation/foundation/memory/retained_memory_budget.h>
#include <beyond_the_stars/navigation/foundation/navigation_domain.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/world/geometry/trajectory_constraint.h>

#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <iostream>
#include <memory>
#include <new>
#include <span>
#include <stdexcept>
#include <utility>

using namespace beyond_the_stars;
using namespace beyond_the_stars::avoidance_detail;
namespace {
void require(bool condition, const char* message) {
    if (!condition)
        throw std::runtime_error(message);
}
class Support final : public TrajectoryConstraint {
public:
    std::uint64_t revision{};
    bool allowed{true};
    TrajectoryConstraintStamp stamp() const override {
        return {navigation_domains::volume, 67, revision};
    }
    bool contains(Vec3 p) const override {
        return p.finite() && allowed;
    }
    bool permitsSegment(Vec3 a, Vec3 b, float radius) const override {
        return contains(a) && contains(b) && radius >= 0;
    }
};
/// A host adapter that deliberately opposes the requested acceleration. The test
/// exercises the common admission, not ORCA's independent plane construction.
class Runtime final : public IntentRuntime {
public:
    std::array<IntentObservation, 2> agents;
    std::size_t count{1}, commits{};
    std::array<std::uint64_t, 2> identities{1, 2};
    bool rejectPublication{};
    int publicationException{};
    bool reactiveAccepted{true};
    bool forecastPrepared{};
    std::array<Vec3, 2> prepared{};
    std::shared_ptr<std::atomic_bool> cancelDuringCertificate;
    std::size_t size() const noexcept override {
        return count;
    }
    float timeStep() const noexcept override {
        return 1.F / 60.F;
    }
    bool observe(std::uint64_t id, IntentObservation& value) const override {
        for (std::size_t i = 0; i < count; ++i)
            if (identities[i] == id) {
                value = agents[i];
                return true;
            }
        return false;
    }
    AvoidanceStepResult prepareReactive() override {
        forecastPrepared = false;
        return {reactiveAccepted ? AvoidanceStepStatus::success
                                 : AvoidanceStepStatus::collisionRejected};
    }
    Vec3 proposed(std::size_t index) const override {
        for (std::size_t i = 0; i < count; ++i)
            if (agents[i].index == index)
                return agents[i].state.velocity;
        return {};
    }
    void commitReactive() noexcept override {
        if (forecastPrepared)
            for (std::size_t i = 0; i < count; ++i) {
                auto& state = agents[i].state;
                const auto velocity = prepared[agents[i].index];
                state.position = integrateKinematicPosition(state.position, velocity, timeStep());
                state.acceleration = (velocity - state.velocity) / timeStep();
                state.velocity = velocity;
            }
        ++commits;
    }
    AvoidanceStepResult prepareForecast(std::span<const Vec3> velocities) override {
        if (rejectPublication)
            return {AvoidanceStepStatus::collisionRejected, 1};
        for (std::size_t i = 0; i < count; ++i) {
            auto& a = agents[i];
            const auto& p = a.profile;
            require(motion_detail::permitsKinematicVelocity(velocities[a.index],
                                                            a.state.velocity,
                                                            a.state.acceleration,
                                                            a.effectiveMaximumSpeed,
                                                            p[3],
                                                            p[4],
                                                            p[5],
                                                            timeStep()),
                    "host recertifies published physical command");
            prepared[a.index] = velocities[a.index];
        }
        forecastPrepared = true;
        if (publicationException == 1)
            throw std::bad_alloc{};
        if (publicationException == 2)
            throw std::length_error("host certificate");
        if (publicationException == 3)
            throw std::runtime_error("host certificate");
        if (cancelDuringCertificate)
            cancelDuringCertificate->store(true);
        return {};
    }
};
struct Fixture {
    std::shared_ptr<Support> support{std::make_shared<Support>()};
    NavigationAgentProfile profile;
    MovementController controller;
    Runtime runtime;
    std::array<AvoidanceMotionIntent, 1> sources;
    Fixture() : profile(makeProfile()), controller(profile), sources{{{1, &controller, 1}}} {
        Path path;
        path.points = {{{0, 0, 0}}, {{3, 0, 0}}};
        require(
            controller.setMotionPlan(MotionPlan::buildConstrained(path, support, profile.radius)),
            "continuous intent fixture");
        auto& a = runtime.agents[0];
        a.profile = intentKinematicProfile(profile);
        a.effectiveMaximumSpeed = profile.maximumSpeed;
        a.radius = profile.radius;
        a.clearanceRadius = profile.radius;
        a.support = support;
        a.stamp = support->stamp();
        prefer();
    }
    static NavigationAgentProfile makeProfile() {
        NavigationAgentProfile p;
        p.radius = .2F;
        p.height = .4F;
        p.maximumSpeed = 2;
        p.maximumAcceleration = 8;
        p.maximumDeceleration = 8;
        p.maximumJerk = 64;
        return p;
    }
    void prefer() {
        const auto command = controller.update(runtime.agents[0].state, runtime.timeStep());
        require(command.valid, "controller supplies a real next command");
        runtime.agents[0].preferred = command.desiredVelocity;
    }
};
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
