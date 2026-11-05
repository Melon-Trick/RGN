// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/navigation/execution.h>
#include <rgn/motion/steering.h>
#include "simulation/scene_world.h"
#include "simulation/movement_descriptions.h"
#include "support/tracking_resource.h"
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
struct Fixture {
    Memory memory;
    bool flight;
    SceneWorld world;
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
    std::unique_ptr<MovementSequence> guide() {
        const std::array<MovementPhase, 3> phases{
            {{model, {}, 2, states[1]}, {model, {}, 2, states[2]}, {model, {}, 2, states[3]}}};
        auto result =
            MovementSequenceBuilder()
                .phases(phases)
                .checks({65536, 1e-7, 1e-7})
                .limits({3, 1 << 18, 1 << 18})
                .prepare({states[0], states[3], {1}}, world, nullptr, {61, 1}, preparation, memory);
        require(result.status == MovementStatus::ready && result.sequence,
                "physical guide prepared");
        return std::move(result.sequence);
    }
    MovementExecution execution(WorkBudget& work, MovementChecks checks = {65536, 1e-7, 1e-7}) {
        return MovementExecution(guide(),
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
}
int main(int argc, char** argv) {
    try {
        if (argc == 3 && std::string_view(argv[1]) == "profile") {
            std::size_t count{};
            const std::string_view text = argv[2];
            const auto value = std::from_chars(text.data(), text.data() + text.size(), count);
            if (value.ec != std::errc{} || value.ptr != text.data() + text.size() || !count
                || count > 1000000)
                return 2;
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
        else
            return 2;
        std::printf("phase policy %s passed\n", argv[1]);
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "phase policy: %s\n", error.what());
        return 1;
    }
}
