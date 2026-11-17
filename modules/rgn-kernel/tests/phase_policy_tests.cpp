// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/navigation/execution.h>
#include <rgn/motion/steering.h>
#include "motion/avoidance/detail/orca_population.h"
#include "simulation/scene_world.h"
#include "simulation/movement_descriptions.h"
#include "support/tracking_resource.h"
#include <algorithm>
#include <array>
#include <charconv>
#include <cstdio>
#include <functional>
#include <limits>
#include <vector>

namespace {
using namespace rgn;
using namespace rgn::studio::simulation;
namespace demo = rgn::studio::simulation::demonstration;
constexpr std::uint64_t credits = 1000000;
void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
struct Memory final : std::pmr::memory_resource {
    rgn_tests::TrackingResource tracked;
    bool armed{};
    std::function<void()> retire;
    void* do_allocate(std::size_t n, std::size_t a) override {
        return tracked.allocate(n, a);
    }
    void do_deallocate(void* p, std::size_t n, std::size_t a) override {
        tracked.deallocate(p, n, a);
        if (armed && retire) {
            armed = false;
            retire();
        }
    }
    bool do_is_equal(const std::pmr::memory_resource& other) const noexcept override {
        return this == &other;
    }
};
struct Policy final : MovementPhasePolicy {
    SourceRevision version{60, 1}, input{61, 1};
    SteeringRegistry steering;
    mutable std::size_t calls{};
    mutable std::vector<MovementObservation> seen;
    std::function<MovementPhaseTarget(const MovementPhaseContext&, WorkContext&)> hook;
    std::function<MovementBodyCheck(
        const MovementPhaseContext&, const MovementCandidate&, MovementTrajectory&, WorkContext&)>
        preparedCheck;
    SourceRevision revision() const noexcept override {
        return version;
    }
    SourceRevision inputRevision() const noexcept override {
        return input;
    }
    MovementPhaseTarget target(const MovementPhaseContext& c, WorkContext& work) const override {
        ++calls;
        seen.push_back(c.observation);
        if (hook)
            return hook(c, work);
        const auto& phase = c.guide.phases()[c.phase];
        auto terminal = phase.candidate.request().terminal;
        if (c.adjustableVelocity) {
            const std::array<SteeringTerm, 1> terms{
                {{steeringAlgorithms::seek,
                  c.guide.phases()[c.phase + 1].candidate.request().terminal.position,
                  1}}};
            const auto preference = steering.evaluate(terms,
                                                      c.observation.state,
                                                      phase.candidate.request().duration,
                                                      {1, 2, 0, 1, 1, 65536},
                                                      work.work,
                                                      work.memory);
            if (preference.status != SteeringStatus::ready)
                return {{MovementStatus::refused, MovementRefusal::capability, {}}, 0};
            terminal.velocity = *preference.velocity;
        }
        return {{MovementStatus::ready, MovementRefusal::none, terminal},
                phase.candidate.program().cost};
    }
    MovementBodyCheck validatePrepared(const MovementPhaseContext& phase,
                                       const MovementCandidate& candidate,
                                       MovementTrajectory& trajectory,
                                       WorkContext& work) const override {
        return preparedCheck
                   ? preparedCheck(phase, candidate, trajectory, work)
                   : MovementPhasePolicy::validatePrepared(phase, candidate, trajectory, work);
    }
};
struct Model final : MovementModel {
    std::shared_ptr<const MovementModel> base;
    bool changePriority{};
    SourceRevision revision() const noexcept override {
        return {59, 1};
    }
    MovementPrediction
    predict(const MovementRequest& r, Vec3 gravity, WorkContext& work) const override {
        auto result = base->predict(r, gravity, work);
        if (changePriority && r.terminal.velocity != Vec3{})
            ++result.program.priority;
        return result;
    }
    MovementSampleResult
    sample(const MovementCandidate& c, double time, WorkContext& work) const override {
        return base->sample(c, time, work);
    }
    MovementBoundsResult
    bounds(const MovementCandidate& c, double a, double b, WorkContext& work) const override {
        return base->bounds(c, a, b, work);
    }
};
struct PolicyWorld final : SceneWorld {
    using SceneWorld::SceneWorld;
    std::function<void(MovementTrajectory&, WorkContext&)> duringValidation;

    MovementBodyCheck validate(const MovementCandidate& candidate,
                               MovementTrajectory& trajectory,
                               WorkContext& work) override {
        if (!duringValidation)
            return SceneWorld::validate(candidate, trajectory, work);
        duringValidation(trajectory, work);
        return physics.answer(MovementStatus::ready);
    }
};
struct Fixture {
    Memory memory;
    bool flight;
    PolicyWorld world;
    std::shared_ptr<Policy> policy = std::make_shared<Policy>();
    std::shared_ptr<Model> model = std::make_shared<Model>();
    std::array<MovementState, 4> states;
    WorkBudget preparation{credits}, physics{credits};
    WorkContext actual{physics, memory};
    ForceHost host;
    explicit Fixture(bool flying = false)
        : flight(flying),
          world({{1}, {58, 1}, flying ? Vec3{} : Vec3{0, -10, 0}, {.1, .1, .1}, !flying, 0, 20},
                flying ? std::vector<Platform>{} : std::vector<Platform>{{-2, 10, -2, 6}}),
          states{{{{0, flying ? 2. : 0., 0},
                   {},
                   flying ? std::nullopt : std::optional{MovementSupport{1}},
                   0},
                  {{2, flying ? 2. : 0., flying ? 1. : 0.},
                   {},
                   flying ? std::nullopt : std::optional{MovementSupport{1}},
                   0},
                  {{4, flying ? 3. : 0., flying ? 2. : 0.},
                   {},
                   flying ? std::nullopt : std::optional{MovementSupport{1}},
                   0},
                  {{6, flying ? 2. : 0., flying ? 3. : 0.},
                   {},
                   flying ? std::nullopt : std::optional{MovementSupport{1}},
                   0}}},
          host(world,
               world,
               {1},
               states[0],
               {2,
                1000,
                20,
                20,
                1e-7,
                1e-7,
                1e-7,
                65536,
                flying ? ForceConstraint::freeSpace : ForceConstraint::support,
                1e-7}) {
        world.domain = Aabb::fromCorners({-2, -2, -2}, {10, 6, 6});
        model->base = MovementBuilder(flying ? demo::flying({20, 40, 20, 10}, {1, 1, 0}, 100)
                                             : demo::walking({20, 40, 20, 10}, {1, 1, 0}))
                          .build({57, 1})
                          .model;
        require(bool(model->base), "declarative host model");
    }
    std::unique_ptr<MovementSequence> guide(bool single = false) {
        const std::array<MovementPhase, 3> phases{
            {{model, {}, 2, states[1]}, {model, {}, 2, states[2]}, {model, {}, 2, states[3]}}};
        auto result = MovementSequenceBuilder()
                          .phases(std::span{phases}.first(single ? 1 : phases.size()))
                          .checks({65536, 1e-7, 1e-7})
                          .limits({3, 1 << 18, 1 << 18})
                          .prepare({states[0], states[single ? 1 : 3], {1}},
                                   world,
                                   nullptr,
                                   {61, 1},
                                   preparation,
                                   memory);
        require(result.status == MovementStatus::ready && result.sequence,
                "physical guide prepared");
        return std::move(result.sequence);
    }
    MovementExecution
    execution(WorkBudget& work, MovementChecks checks = {65536, 1e-7, 1e-7}, bool single = false) {
        return MovementExecution(guide(single),
                                 world,
                                 nullptr,
                                 {1e-6, 1e-6, 1e-6, .125, 65536},
                                 checks,
                                 {62, 1},
                                 work,
                                 memory,
                                 policy);
    }
    ExecutionProposal propose(MovementExecution& e) {
        return e.propose(host.observe({1}, actual), .125);
    }
    void tick(MovementExecution& e) {
        auto proposal = propose(e);
        require(bool(proposal.command), "physical command");
        const auto receipt = host.submit(*proposal.command, actual);
        require(receipt.status == ExecutionReceiptStatus::applied, "physical application");
        e.acknowledge(receipt);
    }
    void finish(MovementExecution& e) {
        for (unsigned i = 0; i < 1000 && e.report().phase != ExecutionPhase::completed; ++i)
            tick(e);
        require(e.report().phase == ExecutionPhase::completed && !host.snapshot().owner
                    && (host.snapshot().state.position - states.back().position).length() < 1e-6
                    && host.snapshot().state.velocity.length() < 1e-6,
                "observed full arrival and release");
    }
    void boundary(MovementExecution& e) {
        for (unsigned i = 0; i < 100 && e.report().movementElapsed < 2; ++i)
            tick(e);
        require(e.report().movementElapsed == 2 && e.report().phase == ExecutionPhase::active
                    && host.snapshot().owner,
                "observed owned junction");
    }
    void stop(MovementExecution& e) {
        e.requestInterruption();
        auto p = propose(e);
        require(p.command && p.command->kind() == MovementCommandKind::interrupt,
                "one physical interruption");
        e.acknowledge(host.submit(*p.command, actual));
        for (unsigned i = 0; i < 1000 && host.stopping(); ++i)
            host.safetyTick(.125, actual);
        e.acknowledge(host.reconcile(p.command->execution(), p.command->sequence(), actual));
        require(e.report().phase == ExecutionPhase::interrupted && !host.snapshot().owner,
                "real stop completes before release");
    }
};
struct Metrics {
    std::uint64_t navigation{}, physics{}, ticks{};
    std::size_t peak{};
};
Metrics composition() {
    Metrics metrics;
    for (bool flight : {false, true}) {
        Fixture f(flight);
        WorkBudget work(credits);
        auto execution = f.execution(work);
        auto first = f.propose(execution);
        require(first.command && first.command->candidate().request().terminal.velocity.length() > 0
                    && f.policy->calls == 1,
                "registry preference becomes a prepared command target");
        require(execution.report().policy && execution.report().policy->targetChanged,
                "diagnostic reports the first changed endpoint before actuation");
        require(f.host.snapshot().state == f.states[0] && !f.host.snapshot().owner,
                "preparation has no physical effects");
        execution.acknowledge(f.host.submit(*first.command, f.actual));
        f.boundary(execution);
        require(f.host.snapshot().state.velocity.length() > 0,
                "independently integrated body passes through the waypoint without stopping");
        const auto observed = f.host.snapshot();
        auto next = f.propose(execution);
        require(next.command && next.command->kind() == MovementCommandKind::transition
                    && f.policy->seen.back().state == observed.state
                    && f.policy->seen.back().version == observed.version
                    && next.command->candidate().request().initial == observed.state,
                "future phase realizes ACTUAL full observation");
        require(execution.report().policy && execution.report().policy->targetChanged,
                "transition diagnostic reports its changed endpoint");
        execution.acknowledge(f.host.submit(*next.command, f.actual));
        f.finish(execution);
        require(f.policy->calls == 3 && execution.report().policy
                    && execution.report().policy->phase == 2
                    && !execution.report().policy->targetChanged,
                "one admission per phase, final endpoint unchanged");
        metrics.navigation += work.used();
        metrics.physics += f.physics.used();
        metrics.ticks += f.host.physicsSteps;
        metrics.peak = std::max(metrics.peak, f.memory.tracked.peak);
    }
    return metrics;
}
void barriers() {
    for (const auto failure :
         {MovementStatus::invalidInput, MovementStatus::memoryLimit, MovementStatus::workLimit}) {
        Fixture f;
        WorkBudget work(credits);
        const MovementChecks checks{65536, 1e-7, 1e-7};
        auto execution = f.execution(work, checks);
        unsigned validations = 0, policyChecks = 0;
        f.world.duringValidation = [&](MovementTrajectory& trajectory, WorkContext& context) {
            ++validations;
            if (failure == MovementStatus::invalidInput) {
                require(trajectory.sample(-1).status == failure, "invalid trajectory sample");
            } else if (failure == MovementStatus::memoryLimit) {
                try {
                    auto* scratch = context.memory.allocate(checks.maximumBytes + 1);
                    context.memory.deallocate(scratch, checks.maximumBytes + 1);
                    throw std::runtime_error("scratch overrun accepted");
                } catch (const std::bad_alloc&) {}
            } else {
                require(!context.work.consume(context.work.limit()), "work overrun refused");
            }
        };
        f.policy->preparedCheck = [&](const auto&, const auto&, auto&, auto&) {
            ++policyChecks;
            return f.world.physics.answer(MovementStatus::ready);
        };
        const auto result = f.propose(execution);
        require(validations == 1 && policyChecks == 0,
                "failed body validation must stop before the phase policy");
        require(!result.command && execution.report().phase == ExecutionPhase::failed
                    && execution.report().problem.movement == failure && work.used() > 0
                    && !f.host.snapshot().owner && f.host.snapshot().time == 0,
                "the preparation keeps the original refusal and publishes no command");
    }
    for (unsigned invalid = 0; invalid < 11; ++invalid) {
        Fixture f;
        WorkBudget work(credits);
        auto execution = f.execution(work);
        f.policy->hook = [&](const auto& c, auto&) {
            if (invalid == 10)
                throw std::runtime_error("host admission fault");
            auto target = c.guide.phases()[c.phase].candidate.request().terminal;
            double cost = 100;
            if (invalid == 0)
                target.position.x += 1;
            else if (invalid == 1)
                target.support.reset();
            else if (invalid == 2)
                ++target.hostState;
            else if (invalid == 3)
                target.velocity.x = std::numeric_limits<double>::infinity();
            else if (invalid == 4)
                cost = -1;
            else if (invalid == 5)
                cost = std::numeric_limits<double>::infinity();
            if (invalid == 6)
                return MovementPhaseTarget{{MovementStatus::ready, MovementRefusal::none, {}},
                                           cost};
            if (invalid == 7)
                return MovementPhaseTarget{
                    {MovementStatus::ready, static_cast<MovementRefusal>(999), target}, cost};
            if (invalid == 9)
                return MovementPhaseTarget{
                    {static_cast<MovementStatus>(999), MovementRefusal::none, {}}, cost};
            if (invalid == 8)
                cost = 0;
            return MovementPhaseTarget{{MovementStatus::ready, MovementRefusal::none, target},
                                       cost};
        };
        auto result = f.propose(execution);
        require(!result.command && execution.report().phase == ExecutionPhase::failed
                    && execution.report().problem.movement
                           == (invalid == 8    ? MovementStatus::refused
                               : invalid == 10 ? MovementStatus::callbackFailure
                                               : MovementStatus::invalidInput)
                    && f.host.snapshot().time == 0 && !f.host.snapshot().owner,
                "endpoint/cost contract cannot relax physical or semantic boundaries");
    }
    {
        Fixture f;
        WorkBudget work(credits);
        auto execution = f.execution(work);
        f.model->changePriority = true;
        require(!f.propose(execution).command
                    && execution.report().problem.movement == MovementStatus::invalidInput,
                "model cannot change priority/effect while realizing target");
    }
    {
        Fixture f;
        WorkBudget work(credits);
        auto execution = f.execution(work);
        f.boundary(execution);
        f.tick(execution);
        f.boundary(execution);
        f.policy->hook = [](const auto& c, auto&) {
            auto target = c.guide.phases()[c.phase].candidate.request().terminal;
            target.velocity = {1, 0, 0};
            return MovementPhaseTarget{{MovementStatus::ready, MovementRefusal::none, target}, 100};
        };
        auto result = f.propose(execution);
        require(!result.command && execution.report().phase == ExecutionPhase::needsInterruption,
                "final velocity cannot change despite a policy request");
        f.stop(execution);
    }
    {
        Fixture f;
        WorkBudget work(credits);
        f.model->base = MovementBuilder(demo::jumping({20, 40, 20, 10}, {1, 1, 0}, 12, 12))
                            .build({57, 1})
                            .model;
        auto execution = f.execution(work);
        auto result = f.propose(execution);
        require(result.command && !execution.report().policy->targetChanged
                    && result.command->candidate().program().initialVelocityChange != Vec3{},
                "takeoff/landing are fixed events, no steering mutation");
    }
    {
        Fixture f;
        WorkBudget work(credits);
        f.model->base = MovementBuilder(demo::jumping({20, 40, 20, 10}, {1, 1, 0}, 12, 12))
                            .build({57, 1})
                            .model;
        auto execution = f.execution(work);
        f.boundary(execution);
        f.host.impulse({0, 1e-8, 0});
        const auto actual = f.host.snapshot();
        auto next = f.propose(execution);
        require(
            next.command && next.command->candidate().request().initial == actual.state
                && next.command->candidate().program().initialVelocityChange.y != 10
                && !execution.report().policy->targetChanged,
            "fixed impulse resolved from tolerated REAL initial velocity, never copied from the old guide");
        execution.acknowledge(f.host.submit(*next.command, f.actual));
        f.finish(execution);
    }
}
void authority() {
    {
        Fixture f;
        WorkBudget work(credits);
        auto execution = f.execution(work);
        auto begin = f.propose(execution);
        require(bool(begin.command), "begin proposal");
        auto receipt = f.host.submit(*begin.command, f.actual);
        const auto calls = f.policy->calls;
        execution.acknowledge(
            {receipt.execution, receipt.sequence, ExecutionReceiptStatus::unknown, {}, {}});
        require(!f.propose(execution).command && f.policy->calls == calls && execution.pending(),
                "unknown receipt blocks all policy re-evaluation");
        receipt.problem = {ExecutionIssue::movementFailure, MovementStatus::workLimit};
        execution.acknowledge(receipt);
        require(execution.report().phase == ExecutionPhase::needsInterruption,
                "applied problem retains real authority");
        auto interruption = f.propose(execution);
        require(interruption.command
                    && interruption.command->kind() == MovementCommandKind::interrupt
                    && interruption.command->candidate().request().terminal.velocity.length() > 0,
                "applied begin adopted realized candidate before later failure");
        execution.acknowledge(f.host.submit(*interruption.command, f.actual));
        f.host.safetyTick(.125, f.actual);
        execution.acknowledge(
            f.host.reconcile(receipt.execution, interruption.command->sequence(), f.actual));
        require(execution.report().phase == ExecutionPhase::interrupted && !f.host.snapshot().owner,
                "reconciled physical stop");
    }
    for (bool reentry : {false, true}) {
        Fixture f;
        WorkBudget work(credits);
        auto execution = f.execution(work);
        f.policy->hook = [&](const auto& c, auto&) {
            if (reentry)
                execution.propose(c.observation, .125);
            else
                execution.requestInterruption();
            return MovementPhaseTarget{{MovementStatus::ready,
                                        MovementRefusal::none,
                                        c.guide.phases()[c.phase].candidate.request().terminal},
                                       100};
        };
        require(!f.propose(execution).command
                    && execution.report().phase
                           == (reentry ? ExecutionPhase::failed : ExecutionPhase::interrupted)
                    && !f.host.snapshot().owner,
                "callback reentry/cancel cannot publish a command");
    }
}
void resources() {
    Fixture reference;
    WorkBudget all(credits);
    auto baseline = reference.execution(all);
    require(bool(reference.propose(baseline).command), "baseline admission work");
    const auto required = all.used();
    for (std::uint64_t cap = 0; cap < required; ++cap) {
        Fixture f;
        WorkBudget work(cap);
        auto execution = f.execution(work);
        const auto live = f.memory.tracked.live;
        require(!f.propose(execution).command
                    && execution.report().problem.movement == MovementStatus::workLimit
                    && f.memory.tracked.live == live && !f.host.snapshot().owner,
                "every insufficient grant refuses without leaks or effects");
    }
    {
        Fixture f;
        WorkBudget exact(required);
        auto execution = f.execution(exact);
        require(bool(f.propose(execution).command) && exact.used() == required,
                "exact cumulative grant succeeds");
    }
    for (unsigned fault = 0; fault < 5; ++fault) {
        Fixture f;
        WorkBudget work(credits);
        auto execution = f.execution(
            work, fault == 0 ? MovementChecks{0, 1e-7, 1e-7} : MovementChecks{65536, 1e-7, 1e-7});
        const auto live = f.memory.tracked.live;
        f.policy->hook = [&](const auto& c, auto& context) {
            std::pmr::vector<int> scratch(&context.memory);
            scratch.resize(8);
            if (fault == 2) {
                f.memory.armed = true;
                f.memory.retire = [&] { execution.requestInterruption(); };
            }
            if (fault == 3)
                f.policy->version = {60, 2};
            if (fault == 4)
                f.world.physics.version = {58, 2};
            return MovementPhaseTarget{{MovementStatus::ready,
                                        MovementRefusal::none,
                                        c.guide.phases()[c.phase].candidate.request().terminal},
                                       100};
        };
        if (fault == 1)
            f.memory.tracked.refuse = true;
        auto result = f.propose(execution);
        f.memory.tracked.refuse = false;
        require(!result.command && !f.host.snapshot().owner && f.memory.tracked.live == live,
                "quota/allocation/retirement/epoch failure cannot leak or issue");
        if (fault < 2)
            require(execution.report().problem.movement
                        == (fault == 0 ? MovementStatus::memoryLimit
                                       : MovementStatus::allocationFailure),
                    "precise nested resource cause");
        if (fault == 2)
            require(execution.report().phase == ExecutionPhase::interrupted,
                    "scratch retirement cancellation observed before physics/publication");
        if (fault >= 3)
            require(execution.report().problem.movement == MovementStatus::stale,
                    "policy/world epoch failure preserved");
    }
}
void integration() {
    Fixture f(true);
    WorkBudget work(credits);
    auto sequence = f.guide();
    std::weak_ptr<const MovementPhasePolicy> lifetime = f.policy;
    {
        MovementExecution execution(std::move(sequence),
                                    f.world,
                                    nullptr,
                                    {1e-6, 1e-6, 1e-6, .125, 65536},
                                    {65536, 1e-7, 1e-7},
                                    {62, 1},
                                    work,
                                    f.memory,
                                    f.policy);
        f.policy.reset();
        require(!lifetime.expired(), "policy pinned beyond builder handle");
        f.finish(execution);
    }
    require(lifetime.expired(), "policy released with authority owner");
    {
        Fixture empty;
        WorkBudget grant(credits);
        auto guide =
            MovementSequenceBuilder().phases({}).checks({0, 0, 0}).limits({0, 0, 0}).prepare(
                {empty.states[0], empty.states[0], {1}},
                empty.world,
                nullptr,
                {61, 1},
                empty.preparation,
                empty.memory);
        require(bool(guide.sequence), "empty coherent guide");
        MovementExecution owner(std::move(guide.sequence),
                                empty.world,
                                nullptr,
                                {0, 0, 0, .125, 0},
                                {0, 0, 0},
                                {62, 1},
                                grant,
                                empty.memory,
                                empty.policy);
        require(!empty.propose(owner).command && owner.report().phase == ExecutionPhase::completed
                    && empty.policy->calls == 0 && !owner.report().policy
                    && empty.host.snapshot().time == 0 && !empty.host.snapshot().owner,
                "empty exact observation completes without invented policy call or actuation");
    }
    {
        Fixture alias;
        WorkBudget grant(credits);
        std::shared_ptr<const MovementPhasePolicy> borrowed(std::shared_ptr<int>{},
                                                            alias.policy.get());
        MovementExecution owner(alias.guide(),
                                alias.world,
                                nullptr,
                                {1e-6, 1e-6, 1e-6, .125, 65536},
                                {65536, 1e-7, 1e-7},
                                {62, 1},
                                grant,
                                alias.memory,
                                borrowed);
        require(!alias.propose(owner).command
                    && owner.report().problem.issue == ExecutionIssue::invalidInput
                    && alias.policy->calls == 0,
                "non-owning alias cannot masquerade as a retained policy");
    }
    Fixture stale;
    WorkBudget initial(credits);
    stale.policy->input = {61, 2};
    auto invalid = stale.execution(initial);
    require(!stale.propose(invalid).command
                && invalid.report().problem.movement == MovementStatus::stale
                && stale.policy->calls == 0,
            "permission bound to exact guide before callbacks");
}

namespace avoidance = rgn::avoidance_detail;
constexpr SourceRevision crowdId{75, 1}, crowdFrame{76, 1}, crowdPolicy{77, 1};
constexpr Vec3 bodyHalf{.1, .1, .1};

AvoidancePopulation population(Fixture& fixture,
                               std::optional<Vec3> peer,
                               double speed,
                               bool cooperative = false,
                               bool staleSelf = false) {
    auto self = fixture.host.observe({1}, fixture.actual);
    if (staleSelf)
        ++self.version;
    const auto envelope = [](Vec3 p) { return *Aabb::fromCorners(p - bodyHalf, p + bodyHalf); };
    std::vector<NeighborObservation> observations{
        {self, envelope(self.state.position), NeighborKnowledge::linearVelocity, crowdPolicy}};
    if (peer) {
        const auto knowledge =
            cooperative ? NeighborKnowledge::linearVelocity : NeighborKnowledge::positionOnly;
        observations.push_back({{{2}, self.source, 1, self.time, {*peer, {}, {}, 0}, {}},
                                envelope(*peer),
                                knowledge,
                                cooperative ? std::optional{crowdPolicy} : std::nullopt});
    }
    const auto source = NeighborPopulationBuilder()
                            .observations(observations)
                            .build({crowdId,
                                    crowdFrame,
                                    self.time,
                                    self.time + 1,
                                    Aabb::fromCorners({-20, -20, -20}, {20, 20, 20})},
                                   {2, 2, 65536},
                                   fixture.preparation,
                                   fixture.memory);
    require(source.status == NeighborStatus::ready && source.source,
            "immutable avoidance fixture snapshot");
    const auto view = AvoidancePopulation::prepare(
        source.source, {2, speed, .25, .04, {0, 1, 0}, 1e-10, 1e-5, 1e-9}, fixture.preparation);
    require(view.status == NeighborStatus::ready && view.population,
            "prepared avoidance population");
    return *view.population;
}

void setGuard(Fixture& fixture,
              AvoidancePopulation view,
              unsigned depth,
              std::size_t capacity = 1,
              double trackingError = 1e-6) {
    fixture.policy->preparedCheck =
        [view = std::move(view), depth, capacity, trackingError](const MovementPhaseContext& c,
                                                                 const MovementCandidate& candidate,
                                                                 MovementTrajectory& path,
                                                                 WorkContext& work) {
            std::array<std::size_t, 1> indices{};
            return avoidance::verifyAvoidancePhase(view,
                                                   {crowdId, crowdFrame, 0, trackingError, depth},
                                                   c.observation,
                                                   candidate,
                                                   path,
                                                   std::span{indices}.first(capacity),
                                                   work);
        };
}

Vec3 diagonal(Fixture& fixture) {
    fixture.states[1].position = {2, fixture.flight ? 3. : 0., 2};
    return {0, fixture.states[0].position.y, 2};
}

void refusedBeforeBegin(Fixture& fixture,
                        MovementExecution& execution,
                        MovementStatus status,
                        MovementRefusal refusal = MovementRefusal::none) {
    const auto before = fixture.host.snapshot();
    const auto result = fixture.propose(execution);
    const auto after = fixture.host.snapshot();
    require(!result.command && result.update.report.phase == ExecutionPhase::failed
                && result.update.report.problem.movement == status
                && result.update.report.problem.refusal == refusal && before.state == after.state
                && before.time == after.time && !after.owner,
            "failed continuous check publishes no begin or body effect");
}

void avoidanceSweep(bool reportMetrics = true) {
    for (bool flight : {false, true}) {
        Fixture fixture(flight);
        const auto peer = diagonal(fixture);
        const auto view = population(fixture, peer, .25);
        setGuard(fixture, view, 0);
        WorkBudget first(credits);
        auto rootOnly = fixture.execution(first, {65536, 1e-7, 1e-7}, true);
        refusedBeforeBegin(
            fixture, rootOnly, MovementStatus::unsupported, MovementRefusal::coverage);

        setGuard(fixture, view, 12);
        WorkBudget refined(credits);
        auto allowed = fixture.execution(refined, {65536, 1e-7, 1e-7}, true);
        const auto initial = fixture.states[0].position;
        const auto segment = fixture.states[1].position - initial;
        const auto ratio = std::clamp(dot(peer - initial, segment) / dot(segment, segment), 0., 1.);
        // The zero-end-velocity cubic lies on this segment. Its geometric
        // minimum distance also bounds the worst peer advance of 0.25*2.
        const auto gap = (peer - (initial + segment * ratio)).length();
        require(gap > 2 * bodyHalf.length() + .04 + .25 * 2,
                "independent diagonal distance proves the fixture is separated");
        for (unsigned step = 0; step < 40 && allowed.report().phase != ExecutionPhase::completed;
             ++step)
            fixture.tick(allowed);
        const auto observed = fixture.host.snapshot();
        require(allowed.report().phase == ExecutionPhase::completed
                    && (observed.state.position - fixture.states[1].position).length() < 1e-6
                    && !observed.owner && observed.time == 2,
                "verified phase executes on the real Ground or Volume test host");
        if (reportMetrics)
            std::printf("swept %s work=%llu preparation_bytes=%zu\n",
                        flight ? "volume" : "ground",
                        static_cast<unsigned long long>(refined.used()),
                        allowed.report().peakPreparationBytes);
    }
}

void avoidanceCandidate() {
    Fixture fixture;
    const auto view = population(fixture, Vec3{1, 0, 0}, 2);
    std::array<std::size_t, 1> indices{};
    std::array<avoidance::VelocityPlane, 1> planes{};
    WorkBudget proposalWork(1000);
    const auto constraints = avoidance::constrainOrca(
        view, {crowdId, crowdFrame, 0, 0, {2, 0, 0}, 2, {}}, indices, planes, proposalWork);
    const auto proposal = avoidance::projectOrca(constraints, planes, {2, 0, 0}, proposalWork);
    require(proposal.status == avoidance::OrcaPopulationStatus::ready && proposal.velocity
                && proposal.velocity->x < -1.5,
            "the D57 instantaneous proposal can retreat from the peer");
    const auto chosen = *proposal.velocity;
    fixture.policy->hook = [chosen](const MovementPhaseContext& c, WorkContext&) {
        require(c.adjustableVelocity, "first phase allows velocity composition");
        auto endpoint = c.guide.phases()[c.phase].candidate.request().terminal;
        endpoint.velocity = chosen;
        return MovementPhaseTarget{{MovementStatus::ready, MovementRefusal::none, endpoint}, 1000};
    };
    setGuard(fixture, view, 12);
    auto verify = std::move(fixture.policy->preparedCheck);
    bool prepared{};
    fixture.policy->preparedCheck = [&,
                                     verify = std::move(verify)](const MovementPhaseContext& c,
                                                                 const MovementCandidate& candidate,
                                                                 MovementTrajectory& path,
                                                                 WorkContext& work) {
        prepared = true;
        // The real trajectory starts left of x=1 and ends to its right on
        // the same line, so it crosses the stationary peer even while its
        // terminal velocity points away.
        const auto first = path.sample(0), last = path.sample(path.duration());
        require(first.status == MovementStatus::ready && last.status == MovementStatus::ready
                    && first.sample.position == Vec3{} && last.sample.position == Vec3{2, 0, 0}
                    && candidate.request().terminal.velocity == chosen
                    && (last.sample.velocity - chosen).length() < 1e-7
                    && first.sample.acceleration.x > 0,
                "guard sees the final accelerated model, not just the requested velocity");
        return verify(c, candidate, path, work);
    };
    WorkBudget executionWork(credits);
    auto execution = fixture.execution(executionWork);
    refusedBeforeBegin(fixture, execution, MovementStatus::unsupported, MovementRefusal::coverage);
    require(prepared, "static world prepared the candidate before the neighbor check");
}

void avoidanceExternal() {
    Fixture fixture;
    const auto peer = diagonal(fixture);
    WorkBudget work(credits);
    // A bounded peer can reach the terminal point at t=2. A group tag on
    // that peer is not evidence that it has adopted a reciprocal command.
    const auto view = population(fixture, peer, 2, true);
    setGuard(fixture, view, 12);
    auto conflict = fixture.execution(work, {65536, 1e-7, 1e-7}, true);
    refusedBeforeBegin(fixture, conflict, MovementStatus::unsupported, MovementRefusal::coverage);

    const auto stationary = population(fixture, peer, 0);
    setGuard(fixture, stationary, 12, 1, 1.25);
    auto drift = fixture.execution(work, {65536, 1e-7, 1e-7}, true);
    refusedBeforeBegin(fixture, drift, MovementStatus::unsupported, MovementRefusal::coverage);
    setGuard(fixture, stationary, 12);
    auto accurate = fixture.execution(work, {65536, 1e-7, 1e-7}, true);
    require(fixture.propose(accurate).command.has_value(),
            "a tighter, explicit continuous tracking bound restores admission");
}

void avoidanceEpochs() {
    Fixture fixture;
    WorkBudget work(credits);
    setGuard(fixture, population(fixture, {}, 0, false, true), 12);
    auto stale = fixture.execution(work);
    refusedBeforeBegin(fixture, stale, MovementStatus::stale);

    setGuard(fixture, population(fixture, {}, 0), 12);
    auto advancing = fixture.execution(work);
    fixture.boundary(advancing);
    const auto atBoundary = fixture.host.snapshot();
    const auto refused = fixture.propose(advancing);
    require(!refused.command && refused.update.report.phase == ExecutionPhase::needsInterruption
                && refused.update.report.problem.movement == MovementStatus::stale
                && fixture.host.snapshot().state == atBoundary.state
                && fixture.host.snapshot().owner == atBoundary.owner,
            "the old snapshot cannot admit a transition under existing ownership");
    fixture.stop(advancing);
}

void avoidanceResources() {
    Fixture fixture;
    const auto peer = diagonal(fixture);
    const auto view = population(fixture, peer, .25);
    WorkBudget work(credits);
    setGuard(fixture, view, 12, 0);
    auto noRoom = fixture.execution(work, {65536, 1e-7, 1e-7}, true);
    refusedBeforeBegin(fixture, noRoom, MovementStatus::phaseLimit);

    setGuard(fixture, view, 12);
    auto noScratch = fixture.execution(work, {0, 1e-7, 1e-7}, true);
    refusedBeforeBegin(fixture, noScratch, MovementStatus::memoryLimit);
    WorkBudget sufficient(credits);
    auto probe = fixture.execution(sufficient, {65536, 1e-7, 1e-7}, true);
    require(fixture.propose(probe).command.has_value(), "measure a complete admission");
    WorkBudget oneShort(sufficient.used() - 1);
    auto exhausted = fixture.execution(oneShort, {65536, 1e-7, 1e-7}, true);
    refusedBeforeBegin(fixture, exhausted, MovementStatus::workLimit);
    WorkBudget exact(sufficient.used());
    auto admission = fixture.execution(exact, {65536, 1e-7, 1e-7}, true);
    require(fixture.propose(admission).command.has_value() && exact.used() == sufficient.used(),
            "exact cumulative grant admits the same phase");
    std::printf("admission credits=%llu peak_preparation_bytes=%zu\n",
                static_cast<unsigned long long>(exact.used()),
                admission.report().peakPreparationBytes);
}

struct TraceFixture {
    rgn_tests::TrackingResource memory;
    MovementObservation self{
        {1}, {58, 1}, 4, 1, {{0, 2, 0}, {2, 0, 0}, {}, 0}, SourceRevision{62, 1}};
    AvoidanceTraceLimits limits{crowdFrame, 1e-6, 1, 65536, 12};

    AvoidancePopulation population(const Aabb& coverage, double horizon = 2) {
        const auto envelope = [](Vec3 p) { return *Aabb::fromCorners(p - bodyHalf, p + bodyHalf); };
        const Vec3 peer{2.2, 2, 0};
        const std::array observations{
            NeighborObservation{
                self, envelope(self.state.position), NeighborKnowledge::linearVelocity, {}},
            NeighborObservation{{{2}, self.source, 1, self.time, {peer, {}, {}, 0}, {}},
                                envelope(peer),
                                NeighborKnowledge::linearVelocity,
                                crowdPolicy}};
        WorkBudget setup(credits);
        const auto source = NeighborPopulationBuilder()
                                .observations(observations)
                                .build({crowdId, crowdFrame, self.time, self.time, coverage},
                                       {2, 2, 65536},
                                       setup,
                                       memory);
        auto built = AvoidancePopulation::prepare(
            source.source, {horizon, .25, .25, .04, {0, 1, 0}, 1e-10, 1e-5, 1e-9}, setup);
        require(built.population.has_value(), "external trace population");
        return *built.population;
    }
    AvoidancePopulation complete(double horizon = 2) {
        return population(*Aabb::fromCorners({-20, -20, -20}, {20, 20, 20}), horizon);
    }
};

void avoidanceTraceMotion() {
    TraceFixture fixture;
    const auto population = fixture.complete();
    const auto& start = fixture.self;
    WorkBudget work(credits);
    WorkContext context{work, fixture.memory};
    const ForceMotion direct{start.state.position, start.state.velocity, {}, {}};
    ForceTrajectory crosses(direct, 0, 2);
    const auto blocked =
        verifyAvoidanceTrace(population, 0, start, crosses, fixture.limits, context);
    require(blocked.status == MovementStatus::unsupported
                && blocked.refusal == MovementRefusal::coverage
                && crosses.sample(2).sample.position.x == 4,
            "clear endpoints and an advertised policy do not admit a crossing");
    const ForceMotion brake{start.state.position, start.state.velocity, {-2, 0, 0}, {}};
    ForceTrajectory stopping(brake, 0, 1);
    const auto stopped =
        verifyAvoidanceTrace(population, 0, start, stopping, fixture.limits, context);
    require(stopped.status == MovementStatus::ready && stopped.source == start.source
                && stopped.coverage == MovementCoverage::wholeMovement
                && stopping.sample(1).sample.velocity == Vec3{},
            "the physical braking trace has a separated stationary endpoint");
    const ForceMotion detour{start.state.position, start.state.velocity, {0, 0, 4}, {}};
    ForceTrajectory bypass(detour, 0, 2);
    require(verifyAvoidanceTrace(population, 0, start, bypass, fixture.limits, context).status
                == MovementStatus::ready,
            "a physically distinct bypass can be separated from the same neighbor");
}

void avoidanceTraceEpochs() {
    TraceFixture fixture;
    const auto population = fixture.complete();
    WorkBudget work(credits);
    WorkContext context{work, fixture.memory};
    const auto& start = fixture.self;
    const ForceMotion brake{start.state.position, start.state.velocity, {-2, 0, 0}, {}};
    ForceTrajectory trace(brake, 0, 1);
    auto stale = start;
    ++stale.version;
    stale.time += .25;
    require(verifyAvoidanceTrace(population, 0, stale, trace, fixture.limits, context).status
                == MovementStatus::stale,
            "old data cannot be rebased onto the latest observation");
    auto wrongFrame = fixture.limits;
    ++wrongFrame.frame.revision;
    require(verifyAvoidanceTrace(population, 0, start, trace, wrongFrame, context).status
                == MovementStatus::invalidInput,
            "an incompatible frame is not combined with the current host");
    const ForceMotion wrongStart{start.state.position, {}, {}, {}};
    ForceTrajectory incorrect(wrongStart, 0, 1);
    require(verifyAvoidanceTrace(population, 0, start, incorrect, fixture.limits, context).status
                == MovementStatus::stale,
            "a motionless trace cannot certify an observed moving body");
    const auto shortHorizon = fixture.complete(.5);
    require(verifyAvoidanceTrace(shortHorizon, 0, start, trace, fixture.limits, context).refusal
                == MovementRefusal::duration,
            "braking needs coverage through its full duration");
    const auto narrow = fixture.population(*Aabb::fromCorners({-1, 1, -1}, {3, 3, 1}));
    const auto uncovered = verifyAvoidanceTrace(narrow, 0, start, trace, fixture.limits, context);
    require(uncovered.status == MovementStatus::unsupported
                && uncovered.refusal == MovementRefusal::coverage,
            "unobserved space inside the reachable query cannot mean empty");
}

void avoidanceTraceResources() {
    TraceFixture fixture;
    const auto population = fixture.complete();
    const auto& start = fixture.self;
    const ForceMotion brake{start.state.position, start.state.velocity, {-2, 0, 0}, {}};
    ForceTrajectory trace(brake, 0, 1);
    const auto retained = fixture.memory.live;
    WorkBudget work(credits);
    WorkContext context{work, fixture.memory};
    auto capped = fixture.limits;
    capped.maximumScratchBytes = 0;
    require(verifyAvoidanceTrace(population, 0, start, trace, capped, context).status
                == MovementStatus::memoryLimit,
            "the actual sweep uses a bounded scratch resource");
    capped = fixture.limits;
    capped.maximumNeighbors = 0;
    require(verifyAvoidanceTrace(population, 0, start, trace, capped, context).status
                == MovementStatus::phaseLimit,
            "a nearby peer cannot be silently dropped");
    const auto before = work.used();
    require(verifyAvoidanceTrace(population, 0, start, trace, fixture.limits, context).status
                == MovementStatus::ready,
            "measure the complete proof");
    const auto required = work.used() - before;
    WorkBudget shortWork(required - 1);
    WorkContext shortContext{shortWork, fixture.memory};
    require(verifyAvoidanceTrace(population, 0, start, trace, fixture.limits, shortContext).status
                == MovementStatus::workLimit,
            "a depleted physical grant cannot authorize an effect");
    WorkBudget exact(required);
    WorkContext exactContext{exact, fixture.memory};
    require(verifyAvoidanceTrace(population, 0, start, trace, fixture.limits, exactContext).status
                    == MovementStatus::ready
                && exact.used() == required && fixture.memory.live == retained,
            "exactly sufficient work succeeds with no retained proof workspace");
}
}
int main(int argc, char** argv) {
    try {
        const std::string_view mode = argc > 1 ? argv[1] : "";
        if (argc == 3 && (mode == "profile" || mode == "profile-avoidance")) {
            std::size_t count{};
            const std::string_view text = argv[2];
            const auto value = std::from_chars(text.data(), text.data() + text.size(), count);
            if (value.ec != std::errc{} || value.ptr != text.data() + text.size() || !count
                || count > 1000000)
                return 2;
            if (mode == "profile-avoidance") {
                for (std::size_t i = 0; i < count; ++i)
                    avoidanceSweep(false);
                std::printf("sets=%zu observed_phases=%zu root_refusals=%zu\n",
                            count,
                            2 * count,
                            2 * count);
                return 0;
            }
            Metrics total;
            for (std::size_t i = 0; i < count; ++i) {
                const auto m = composition();
                total.navigation += m.navigation;
                total.physics += m.physics;
                total.ticks += m.ticks;
                total.peak = std::max(total.peak, m.peak);
            }
            std::printf(
                "sets=%zu journeys=%zu nav=%llu physics=%llu ticks=%llu peak_pmr=%zu execution_control=%zu report=%zu\n",
                count,
                count * 2,
                static_cast<unsigned long long>(total.navigation),
                static_cast<unsigned long long>(total.physics),
                static_cast<unsigned long long>(total.ticks),
                total.peak,
                sizeof(MovementExecution),
                sizeof(ExecutionReport));
            return 0;
        }
        if (argc != 2)
            return 2;
        const std::string_view category = argv[1];
        if (category == "composition")
            composition();
        else if (category == "barriers")
            barriers();
        else if (category == "authority")
            authority();
        else if (category == "resources")
            resources();
        else if (category == "integration")
            integration();
        else if (category == "avoidance-sweep")
            avoidanceSweep();
        else if (category == "avoidance-candidate")
            avoidanceCandidate();
        else if (category == "avoidance-external")
            avoidanceExternal();
        else if (category == "avoidance-epochs")
            avoidanceEpochs();
        else if (category == "avoidance-resources")
            avoidanceResources();
        else if (category == "avoidance-trace-motion")
            avoidanceTraceMotion();
        else if (category == "avoidance-trace-epochs")
            avoidanceTraceEpochs();
        else if (category == "avoidance-trace-resources")
            avoidanceTraceResources();
        else
            return 2;
        std::printf("phase policy %s passed\n", argv[1]);
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "phase policy: %s\n", error.what());
        return 1;
    }
}
