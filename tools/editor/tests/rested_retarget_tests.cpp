#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/motion/agent/agent_profile.h>
#include <rgn/motion/agent/controller_identifier_storage.h>
#include <rgn/motion/control/arrival/controller.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/navigation_motion_schedule.h>
#include <rgn/motion/control/schedule/terminal_preview.h>
#include <rgn/motion/trajectory/motion_plan.h>
#include <rgn/motion/trajectory/smoothing_mode.h>
#include <rgn/navigation/foundation/navigation_action.h>
#include <rgn/navigation/foundation/navigation_domain.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/navigation/ground/ground_navigation_provider.h>
#include <rgn/planning/coordination/navigation_arrival_layout.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/core/query_options.h>
#include <rgn/world/geometry/trajectory_constraint.h>

#include <array>
#include <atomic>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <functional>
#include <iostream>
#include <memory>
#include <new>
#include <optional>
#include <utility>
#include <vector>

#include <rgn_editor/actors/behavior/behavior.h>
#include <rgn_editor/actors/runtime/actor_state.h>
#include <rgn_editor/coordination/arrival/placement.h>
#include <rgn_editor/coordination/arrival/rested_retarget.h>
#include <rgn_editor/scene/document.h>

#include "../src/coordination/arrival/plan_preparation.h"
#include "../src/coordination/arrival/recovery_policy.h"
#include "assertions.h"

namespace {
using namespace rgn;
using namespace rgn_editor;
using editor_tests::require;
class FlatSupport final : public TrajectoryConstraint {
public:
    mutable std::function<void()> onQuery;
    std::uint64_t revision{1};
    bool permits{true};
    [[nodiscard]] TrajectoryConstraintStamp stamp() const override {
        return {navigation_domains::ground, 17, revision};
    }
    [[nodiscard]] bool contains(Vec3 point) const override {
        return point.finite() && point.z == 0;
    }
    [[nodiscard]] bool permitsSegment(Vec3 a, Vec3 b, float) const override {
        if (onQuery) {
            auto callback = std::exchange(onQuery, {});
            callback();
        }
        return permits && contains(a) && contains(b);
    }
};
struct Fixture {
    Document document;
    std::shared_ptr<FlatSupport> support{std::make_shared<FlatSupport>()};
    std::vector<ActorState> actors;
    Fixture() {
        document.actors.resize(3);
        document.arrivalPlacement.enabled = true;
        document.arrivalPlacement.allowRestedRetarget = true;
        document.arrivalPlacement.maximumPreparationBytes = 65536;
        document.actors[0].goal = document.actors[1].goal = document.actors[2].goal = {};
        const auto ground = std::make_shared<GroundNavigationProvider>();
        actors.resize(3);
        for (std::size_t i = 0; i < actors.size(); ++i) {
            auto& definition = document.actors[i];
            definition.controller.arrivalRadius(4);
            definition.controller.waypointTolerance = .25F;
            definition.controller.motionPlan.smoothing.mode = SmoothingMode::linear;
            auto& actor = actors[i];
            actor.position = {static_cast<float>(i) - 1, 0, 0};
            actor.targets = {definition.goal};
            actor.arrivalSubset = NavigationArrivalSubset{{.5F, 0, 0}, .25F};
            actor.groundProvider = ground;
            Path path;
            path.points = {{{-3, 0, 0}}, {{.5F, 0, 0}}};
            actor.controller = MovementController(definition.profile, definition.controller);
            require(actor.controller.setMotionPlan(MotionPlan::buildConstrained(
                        std::move(path), support, 0, definition.controller.motionPlan)),
                    "fixture source has retained single Ground support");
            actor.runnable = true;
        }
        actors.back().arrived = actors.back().parked = true;
        actors.back().position = {4, 0, 0};
    }
};
auto paths(const Fixture& fixture) {
    std::vector<const Path*> result;
    result.reserve(fixture.actors.size());
    for (const auto& actor : fixture.actors)
        result.push_back(actor.controller.motionPlan()->sharedPath().get());
    return result;
}
void unchanged(const Fixture& fixture, const std::vector<const Path*>& before) {
    require(paths(fixture) == before, "refusal preserves every live plan");
    for (const auto& actor : fixture.actors)
        require(!actor.restedRetargeted && !actor.controller.isBraking(),
                "refusal restores owner braking without declaring arrival");
}
void publication() {
    Fixture fixture;
    const auto before = paths(fixture);
    const std::array<std::weak_ptr<const Path>, 2> retired{
        fixture.actors[0].controller.motionPlan()->sharedPath(),
        fixture.actors[1].controller.motionPlan()->sharedPath()};
    auto recovery = makeRestedArrivalRetarget(fixture.document.arrivalPlacement);
    recovery->update(fixture.document, fixture.actors, 1.F / 60, true);
    require(recovery->audit().phase == RestedRetargetPhase::published
                && recovery->audit().publications == 1 && recovery->audit().endpoints == 2,
            "complete cohort publishes pending endpoints together");
    for (std::size_t i = 0; i < 2; ++i) {
        auto& actor = fixture.actors[i];
        const auto* plan = actor.controller.motionPlan();
        require(plan->path().points.size() == 1
                    && plan->path().points.front().position == actor.position
                    && actor.arrivalSubset->position == actor.position
                    && actor.arrivalSubset->tolerance == .25F && actor.targets.front() == Vec3{}
                    && actor.restedRetargeted && !actor.arrived && !actor.parked,
                "publication preserves requested goal/precision and leaves terminal policy to real "
                "controller");
        const auto command = actor.controller.update(actor.observedMovement(), 1.F / 60);
        require(command.valid && command.reachedPathEnd && command.desiredVelocity == Vec3{}
                    && command.desiredAcceleration == Vec3{},
                "real one-point controller acknowledges rest without pose snapping");
    }
    require(fixture.actors.back().controller.motionPlan()->sharedPath().get() == before.back()
                && fixture.actors.back().position == Vec3{4, 0, 0}
                && !fixture.actors.back().restedRetargeted,
            "completed boundary member is stationary and unmodified");
    require(retired[0].expired() && retired[1].expired(),
            "published support does not retain replaced source plans or their curves");
    recovery->update(fixture.document, fixture.actors, 1.F / 60, true);
    require(recovery->audit().publications == 1, "published owner never replays installation");
}
void repeatedSupportOwnership() {
    for (const bool curved : {false, true}) {
        Fixture fixture;
        if (curved) {
            for (std::size_t i = 0; i < 2; ++i) {
                Path path;
                path.points = {{{-3, -1, 0}}, {{-1, 0, 0}}, {{.5F, 0, 0}}};
                auto settings = fixture.document.actors[i].controller.motionPlan;
                settings.smoothing.mode = SmoothingMode::cubicHermite;
                const auto source =
                    MotionPlan::buildConstrained(path, fixture.support, 0, settings);
                require(source.trajectory() && fixture.actors[i].controller.setMotionPlan(source),
                        "curved source is certified before repeated replacements");
            }
        }
        for (std::size_t round = 0; round < 32; ++round) {
            const std::array<std::weak_ptr<const Path>, 2> retired{
                fixture.actors[0].controller.motionPlan()->sharedPath(),
                fixture.actors[1].controller.motionPlan()->sharedPath()};
            auto recovery = makeRestedArrivalRetarget(fixture.document.arrivalPlacement);
            recovery->update(fixture.document, fixture.actors, 1.F / 60, true);
            require(recovery->audit().publications == 1 && retired[0].expired()
                        && retired[1].expired(),
                    "each replacement retires its complete previous payload, without a chain");
            for (std::size_t i = 0; i < 2; ++i)
                require(fixture.actors[i].controller.motionPlan()->constraint()
                            == fixture.support.get(),
                        "every replacement preserves the independently owned terrain identity");
        }
        const std::weak_ptr<FlatSupport> terrain = fixture.support;
        fixture.support.reset();
        require(!terrain.expired(), "installed controllers keep their independent terrain alive");
        fixture.actors.clear();
        require(terrain.expired(), "last controller release also retires terrain without a cycle");
    }
}
void braking() {
    Fixture fixture;
    fixture.actors[0].velocity = {.1F, 0, 0};
    const auto before = paths(fixture);
    auto recovery = makeRestedArrivalRetarget(fixture.document.arrivalPlacement);
    recovery->update(fixture.document, fixture.actors, 1.F / 60, true);
    require(recovery->audit().phase == RestedRetargetPhase::braking && paths(fixture) == before
                && fixture.actors[0].controller.isBraking()
                && fixture.actors[1].controller.isBraking()
                && !fixture.actors.back().controller.isBraking(),
            "request braking only for pending members before physical host step");
    // External test observation, not a physics qualification. Integration replays below
    // exercise the actual native physical admission and strict swept-body audit.
    fixture.actors[0].velocity = {};
    recovery->update(fixture.document, fixture.actors, 1.F / 60, true);
    require(recovery->audit().phase == RestedRetargetPhase::published,
            "actual resting observations are required before endpoint installation");
}
void refusals() {
    const std::array expected{PathStatus::invalidRequest,
                              PathStatus::invalidRequest,
                              PathStatus::noPath,
                              PathStatus::budgetExceeded,
                              PathStatus::staleVolume,
                              PathStatus::staleVolume,
                              PathStatus::staleVolume};
    for (int mode = 0; mode < 7; ++mode) {
        Fixture fixture;
        const auto before = paths(fixture);
        switch (mode) {
            case 0:
                fixture.document.actors[0].behavior.kind = BehaviorKind::loop;
                break;
            case 1:
                fixture.document.actors[0].behavior.points = {{2, 0, 0}};
                break;
            case 2:
                fixture.support->permits = false;
                break;
            case 3:
                fixture.document.arrivalPlacement.maximumPreparationBytes = 1;
                break;
            case 4:
                fixture.support->onQuery = [&] { ++fixture.document.revision; };
                break;
            case 5:
                fixture.support->onQuery = [&] { ++fixture.support->revision; };
                break;
            case 6:
                fixture.support->onQuery = [&] { fixture.actors[0].position.x += .125F; };
                break;
            default:
                require(false, "unknown refusal fixture");
                break;
        }
        auto recovery = makeRestedArrivalRetarget(fixture.document.arrivalPlacement);
        recovery->update(fixture.document, fixture.actors, 1.F / 60, true);
        require(recovery->audit().publications == 0,
                "denial/failure cannot publish a cohort prefix");
        require(recovery->audit().status == expected[static_cast<std::size_t>(mode)],
                "failure cause remains distinct");
        unchanged(fixture, before);
    }
}
void cancellationAndResume() {
    Fixture fixture;
    fixture.actors[0].velocity = {.1F, 0, 0};
    auto cancel = std::make_shared<std::atomic_bool>(false);
    fixture.document.actors[1].query.execution.cancellationFlag = cancel;
    auto recovery = makeRestedArrivalRetarget(fixture.document.arrivalPlacement);
    const auto before = paths(fixture);
    recovery->update(fixture.document, fixture.actors, 1.F / 60, true);
    cancel->store(true);
    recovery->update(fixture.document, fixture.actors, 1.F / 60, true);
    require(recovery->audit().status == PathStatus::cancelled
                && recovery->audit().publications == 0,
            "participant cancellation remains distinct during collective braking");
    unchanged(fixture, before);
    Fixture stale;
    stale.actors[0].velocity = {.1F, 0, 0};
    recovery = makeRestedArrivalRetarget(stale.document.arrivalPlacement);
    recovery->update(stale.document, stale.actors, 1.F / 60, true);
    recovery->update(stale.document, stale.actors, 1.F / 60, false);
    require(recovery->audit().status == PathStatus::staleVolume
                && !stale.actors[0].controller.isBraking(),
            "stale owner abandons only its own brake request");
}
void compareTerminal(const MovementController& source,
                     const MovementState& initial,
                     float scale,
                     float step,
                     float speed,
                     double hold) {
    auto state = initial;
    state.position.x *= scale;
    state.velocity = {speed * scale, 0, 0};
    NavigationMotionScheduleSettings settings;
    settings.brake().step(step).steps(256).hold(hold);
    const auto materialized = buildMotionSchedule(source, state, settings);
    RetainedMemoryBudget budget(65536);
    const auto preview = motion_detail::previewTerminalMotion(source, state, settings, budget, {});
    require(materialized.status == PathStatus::success && preview.status == materialized.status
                && preview.steps == materialized.steps && budget.used() == 0,
            "terminal sink preserves the native materialized rollout result");
    const auto& a = preview.terminal;
    const auto& b = materialized.terminal;
    require(a.position == b.position && a.velocity == b.velocity && a.acceleration == b.acceleration
                && a.forward == b.forward && a.up == b.up && a.support == b.support,
            "terminal states are bit-identical across scale/step/dynamics/dwell");
}
void terminalPreview() {
    Fixture fixture;
    const auto& source = fixture.actors.front().controller;
    std::size_t variants{};
    for (float scale : {.25F, 1.F, 4.F})
        for (float step : {1.F / 60, .05F})
            for (float speed : {.05F, .2F, .6F})
                for (double hold : {0., .1}) {
                    compareTerminal(source,
                                    fixture.actors.front().observedMovement(),
                                    scale,
                                    step,
                                    speed,
                                    hold);
                    ++variants;
                }
    RetainedMemoryBudget budget(65536), tiny(1);
    NavigationMotionScheduleSettings settings;
    settings.brake();
    require(motion_detail::previewTerminalMotion(
                source, fixture.actors.front().observedMovement(), settings, tiny, {})
                        .status
                    == PathStatus::budgetExceeded
                && tiny.used() == 0,
            "snapshot identifiers are admitted before copying");
    QueryControl control;
    control.memoryBudget = std::make_shared<RetainedMemoryBudget>(1);
    require(motion_detail::previewTerminalMotion(
                source, fixture.actors.front().observedMovement(), settings, budget, control)
                        .status
                    == PathStatus::budgetExceeded
                && budget.used() == 0 && control.memoryBudget->used() == 0,
            "distinct execution ledger is honored");
    require(motion_detail::previewTerminalMotion(
                source, fixture.actors.front().observedMovement(), settings, budget, {}, &control)
                        .status
                    == PathStatus::budgetExceeded
                && budget.used() == 0,
            "distinct outer cohort ledger is honored");
    control.memoryBudget.reset();
    control.cancellationFlag = std::make_shared<std::atomic_bool>(true);
    require(motion_detail::previewTerminalMotion(
                source, fixture.actors.front().observedMovement(), settings, budget, {}, &control)
                        .status
                    == PathStatus::cancelled
                && budget.used() == 0,
            "outer cohort cancellation is polled inside the shared rollout");
    control.cancellationFlag.reset();
    control.deadline = std::chrono::steady_clock::now();
    require(motion_detail::previewTerminalMotion(
                source, fixture.actors.front().observedMovement(), settings, budget, {}, &control)
                        .status
                    == PathStatus::timedOut
                && budget.used() == 0,
            "outer cohort deadline is polled inside the shared rollout");
    std::cout << "terminal preview variants=" << variants << '\n';
}
void profileTransfer() {
    Fixture fixture;
    auto profile = fixture.actors.front().controller.agent();
    for (std::uint64_t i = 0; i < 32; ++i) {
        require(profile.domains.allow(NavDomain::fromValue(100 + i)),
                "fixture extends domain identities");
        require(profile.actions.allow(NavAction::fromValue(200 + i)),
                "fixture extends action identities");
    }
    const auto bytes = motion_detail::controllerIdentifierStorage(profile);
    require(bytes
                && *bytes
                       == profile.domains.values().size() * sizeof(NavDomain)
                              + profile.actions.values().size() * sizeof(NavAction),
            "shared accounting counts both extensible identifier families");
    auto captured = profile;
    const auto* domains = captured.domains.values().data();
    const auto* actions = captured.actions.values().data();
    const auto moved =
        motion_detail::makeArrivalRegionController(*fixture.actors.front().controller.motionPlan(),
                                                   std::move(captured),
                                                   fixture.document.actors.front().controller,
                                                   .25F);
    require(moved && moved->agent().domains.values().data() == domains
                && moved->agent().actions.values().data() == actions,
            "private admitted profile transfers arrays without another identifier copy");
    const auto borrowed =
        motion_detail::makeArrivalRegionController(*fixture.actors.front().controller.motionPlan(),
                                                   profile,
                                                   fixture.document.actors.front().controller,
                                                   .25F);
    require(borrowed && borrowed->agent().domains.values().data() != profile.domains.values().data()
                && borrowed->agent().actions.values().data() != profile.actions.values().data(),
            "borrowed entry retains independent identifier ownership");
}
class ObservedPreparation final : public arrival_detail::IArrivalPlanPreparation {
public:
    bool configurationCurrent(const ArrivalPlacementPolicy& policy) const noexcept override {
        return arrival_detail::restedEndpointPreparation().configurationCurrent(policy);
    }
    mutable std::size_t calls{};
    mutable std::weak_ptr<RetainedMemoryBudget> ledger;
    std::size_t refuseAt{};
    PathStatus refusal{PathStatus::noPath};
    bool throwAllocation{};
    PathStatus prepare(const ActorState& actor,
                       MovementControllerSettings settings,
                       const arrival_detail::ArrivalPlanInput& source,
                       NavigationArrivalSubset subset,
                       arrival_detail::PreparedArrivalPlan& output,
                       const std::shared_ptr<RetainedMemoryBudget>& budget,
                       std::size_t& peak) const override {
        ++calls;
        ledger = budget;
        require(!actor.restedRetargeted && actor.position == source.position,
                "preparation borrows the exact rested source before installation");
        if (calls == refuseAt) {
            if (throwAllocation)
                throw std::bad_alloc{};
            return refusal;
        }
        return arrival_detail::restedEndpointPreparation().prepare(
            actor, std::move(settings), source, subset, output, budget, peak);
    }
};
void preparationSubstitution() {
    for (const auto status :
         {PathStatus::noPath, PathStatus::cancelled, PathStatus::budgetExceeded})
        for (const auto call : {1U, 2U}) {
            Fixture fixture;
            const auto before = paths(fixture);
            ObservedPreparation preparation;
            preparation.refuseAt = call;
            preparation.refusal = status;
            auto recovery =
                arrival_detail::makeRestedArrivalRetarget(fixture.document.arrivalPlacement,
                                                          preparation,
                                                          arrival_detail::restedEndpointPolicy());
            recovery->update(fixture.document, fixture.actors, 1.F / 60, true);
            require(recovery->audit().status == status && preparation.calls == call,
                    "coordinator preserves an injected preparation refusal and stops the cohort");
            unchanged(fixture, before);
            require(preparation.ledger.lock() && preparation.ledger.lock()->used() == 0,
                    "partial preparation releases every admitted payload without publication");
        }
    Fixture fixture;
    const auto before = paths(fixture);
    ObservedPreparation preparation;
    preparation.refuseAt = 2;
    preparation.throwAllocation = true;
    auto recovery = arrival_detail::makeRestedArrivalRetarget(
        fixture.document.arrivalPlacement, preparation, arrival_detail::restedEndpointPolicy());
    recovery->update(fixture.document, fixture.actors, 1.F / 60, true);
    require(recovery->audit().status == PathStatus::budgetExceeded && preparation.calls == 2,
            "allocation exception retires the first prepared member before any group swap");
    unchanged(fixture, before);
    require(preparation.ledger.lock() && preparation.ledger.lock()->used() == 0,
            "exception unwinding releases admitted partial preparation");
    preparation.calls = preparation.refuseAt = 0;
    preparation.throwAllocation = false;
    recovery->update(fixture.document, fixture.actors, 1.F / 60, true);
    require(recovery->audit().publications == 1 && preparation.calls == 2,
            "same contract accepts the conforming strategy and publishes the complete group once");
    fixture.document.arrivalPlacement.allowRestedRetarget = false;
    require(!arrival_detail::makeRestedArrivalRetarget(fixture.document.arrivalPlacement,
                                                       preparation,
                                                       arrival_detail::restedEndpointPolicy())
                && preparation.calls == 2,
            "composition never bypasses the existing explicit permission");
}
void preparationConfigurationSnapshot() {
    Fixture fixture;
    const auto& actor = fixture.actors.front();
    const auto* plan = actor.controller.motionPlan();
    auto settings = fixture.document.actors.front().controller;
    auto budget = std::make_shared<RetainedMemoryBudget>(65536);
    const arrival_detail::ArrivalPlanInput source{
        0, actor.position, plan->constraint(), plan->clearanceRadius()};
    fixture.support->onQuery = [&] { settings.motionPlan.fitting.maximumSamples = 0; };
    std::size_t peak{};
    {
        arrival_detail::PreparedArrivalPlan output;
        const auto status = arrival_detail::restedEndpointPreparation().prepare(
            actor, settings, source, {actor.position, .25F}, output, budget, peak);
        require(status == PathStatus::success && output.controller
                    && settings.motionPlan.fitting.maximumSamples == 0,
                "configuration is owned before a terrain callback changes the caller's source");
        const auto command = output.controller->update(actor.observedMovement(), 1.F / 60);
        require(command.valid && command.reachedPathEnd && peak > 0 && budget->used() > 0
                    && !actor.restedRetargeted,
                "preparation stages an admitted native controller without publishing it");
    }
    require(budget->used() == 0, "uninstalled prepared payload releases its entire admission");
}
} // namespace
int main() {
    try {
        publication();
        repeatedSupportOwnership();
        braking();
        refusals();
        cancellationAndResume();
        terminalPreview();
        profileTransfer();
        preparationSubstitution();
        preparationConfigurationSnapshot();
        std::cout << "rested retarget owner contracts passed\n";
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
