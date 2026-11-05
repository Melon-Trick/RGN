// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/navigation/execution.h>
#include <rgn/movement/movement_builder.h>
#include "simulation/scene_world.h"
#include "simulation/movement_descriptions.h"
#include "support/tracking_resource.h"
#include <array>
#include <charconv>
#include <cstdio>
#include <string_view>

namespace {
using namespace rgn;
using namespace rgn::studio::simulation;
namespace demo = rgn::studio::simulation::demonstration;
constexpr std::uint64_t credits = 1000000;
constexpr SourceRevision identity{90, 1};
void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
struct Queries final : MovementEndpointQueries {
    SourceRevision version{80, 1};
    MovementState middle{{4, 0, 0}, {1, 0, 0}, MovementSupport{1}, 0};
    SourceRevision revision() const noexcept override {
        return version;
    }
    MovementEndpointResult
    resolve(MovementEndpointQuery, const MovementEndpointContext&, WorkContext& c) override {
        if (!c.work.consume(1))
            return {MovementStatus::workLimit, MovementRefusal::none, {}};
        return {MovementStatus::ready, MovementRefusal::none, middle};
    }
};
struct MutableModel final : MovementModel {
    std::shared_ptr<const MovementModel> base;
    SourceRevision version{82, 1};
    explicit MutableModel(std::shared_ptr<const MovementModel> base) : base(std::move(base)) {}
    SourceRevision revision() const noexcept override {
        return version;
    }
    MovementPrediction predict(const MovementRequest& r, Vec3 g, WorkContext& c) const override {
        return base->predict(r, g, c);
    }
    MovementSampleResult
    sample(const MovementCandidate& p, double t, WorkContext& c) const override {
        return base->sample(p, t, c);
    }
    MovementBoundsResult
    bounds(const MovementCandidate& p, double a, double b, WorkContext& c) const override {
        return base->bounds(p, a, b, c);
    }
};
struct Fixture {
    rgn_tests::TrackingResource memory;
    SceneWorld world{{{1}, {81, 1}, {0, -10, 0}, {.2, .5, .2}, true, 0, 20}, {{-2, 12, -2, 2}}};
    Queries queries;
    MovementState initial{{0, 0, 0}, {1, 0, 0}, MovementSupport{1}, 0},
        goal{{8, 0, 0}, {}, MovementSupport{1}, 0};
    std::shared_ptr<const MovementModel> model =
        MovementBuilder(demo::walking({20, 40, 20, 10}, {1, 2, 0})).build({83, 1}).model;
    std::shared_ptr<MutableModel> second = std::make_shared<MutableModel>(model);
    WorkBudget preparation{credits}, physics{credits};
    WorkContext physical{physics, memory};
    ForceHost host{world,
                   world,
                   {1},
                   initial,
                   {2, 1000, 20, 20, 1e-7, 1e-7, 1e-7, 1 << 16, ForceConstraint::support, 1e-7}};
    std::unique_ptr<MovementSequence> prepare() {
        const std::array<MovementPhase, 2> phases{
            {{model, MovementEndpointQuery{0}, 2}, {second, {}, 2}}};
        auto p = MovementSequenceBuilder()
                     .phases(phases)
                     .checks({1 << 16, 1e-7, 1e-7})
                     .limits({2, 1 << 18, 1 << 18})
                     .prepare({initial, goal, {1}}, world, &queries, {84, 1}, preparation, memory);
        require(p.status == MovementStatus::ready && p.sequence, "sequence prepared");
        return std::move(p.sequence);
    }
    MovementExecution session(WorkBudget& work, MovementChecks checks = {1 << 16, 1e-7, 1e-7}) {
        return MovementExecution(prepare(),
                                 world,
                                 &queries,
                                 {1e-6, 1e-6, 1e-6, .125, 1 << 16},
                                 checks,
                                 identity,
                                 work,
                                 memory);
    }
    ExecutionProposal propose(MovementExecution& e, double step = .125) {
        return e.propose(host.observe({1}, physical), step);
    }
    ExecutionReceipt apply(MovementExecution& e, double step = .125) {
        auto proposal = propose(e, step);
        require(bool(proposal.command), "sequence command emitted");
        auto receipt = host.submit(*proposal.command, physical);
        require(receipt.status == ExecutionReceiptStatus::applied, "sequence physical application");
        e.acknowledge(receipt);
        return receipt;
    }
    void boundary(MovementExecution& e) {
        for (unsigned tick = 0; tick < 100 && e.report().movementElapsed < 2; ++tick)
            apply(e);
        require(e.report().phase == ExecutionPhase::active && e.report().movementIndex == 0
                    && e.report().movementElapsed == 2,
                "intermediate phase reached");
        require(host.snapshot().owner == identity && host.snapshot().state.velocity.x == 1,
                "nonstationary junction keeps owner");
    }
    void finish(MovementExecution& e, double step = .125) {
        for (unsigned tick = 0; tick < 100 && e.report().phase != ExecutionPhase::completed; ++tick)
            apply(e, step);
        require(e.report().phase == ExecutionPhase::completed && !host.snapshot().owner,
                "whole observed sequence completed");
        require((host.snapshot().state.position - goal.position).length() <= 1e-6
                    && host.snapshot().state.velocity.length() <= 1e-6,
                "physical terminal state");
    }
    void stop(MovementExecution& e) {
        e.requestInterruption();
        auto proposed = propose(e);
        require(proposed.command && proposed.command->kind() == MovementCommandKind::interrupt,
                "one interruption for the sequence");
        e.acknowledge(host.submit(*proposed.command, physical));
        for (unsigned tick = 0; tick < 100 && host.stopping(); ++tick)
            host.safetyTick(.125, physical);
        require(!host.stopping(), "host finite physical braking");
        e.acknowledge(
            host.reconcile(proposed.command->execution(), proposed.command->sequence(), physical));
        require(e.report().phase == ExecutionPhase::interrupted && !host.snapshot().owner
                    && host.snapshot().state.velocity == Vec3{},
                "stopped with observed owner release");
    }
};
void protocol() {
    Fixture f;
    WorkBudget nav(credits);
    auto e = f.session(nav);
    f.boundary(e);
    auto transition = f.propose(e);
    require(transition.command && transition.command->kind() == MovementCommandKind::transition,
            "transition command");
    require(transition.command->before().owner == identity
                && transition.command->before().state.velocity.x == 1,
            "same authority and nonzero velocity");
    const auto receipt = f.host.submit(*transition.command, f.physical);
    const auto applications = f.host.appliedCommands;
    auto unknown = receipt;
    unknown.status = ExecutionReceiptStatus::unknown;
    unknown.observation.reset();
    e.acknowledge(unknown);
    require(!f.propose(e).command && e.report().authority == ExecutionAuthority::unknown,
            "unknown transition cannot implicitly replay");
    auto foreign = receipt;
    ++foreign.sequence;
    require(e.acknowledge(foreign).event == ExecutionEvent::ignored,
            "foreign transition receipt ignored");
    require(f.host.submit(*transition.command, f.physical).status == ExecutionReceiptStatus::applied
                && f.host.appliedCommands == applications,
            "target transition idempotence");
    e.acknowledge(f.host.reconcile(receipt.execution, receipt.sequence, f.physical));
    require(e.report().movementIndex == 1 && e.report().elapsed == 2
                && e.report().movementElapsed == 0 && f.host.snapshot().owner == identity,
            "transition keeps global clock/owner");
    require(e.acknowledge(receipt).event == ExecutionEvent::ignored, "late transition ignored");
    const auto advanced = f.apply(e);
    const auto beforeLate = f.host.appliedCommands;
    require(f.host.submit(*transition.command, f.physical).status == ExecutionReceiptStatus::unknown
                && f.host.appliedCommands == beforeLate,
            "uncached old transition is unknown, no new effects");
    require(f.host.reconcile(advanced.execution, advanced.sequence, f.physical).status
                == ExecutionReceiptStatus::applied,
            "late command must not replace current reconciliation receipt");
    f.finish(e);
    require(e.report().elapsed == 4 && f.host.physicsSteps == 32, "phase count and global time");
    {
        Fixture denied;
        WorkBudget work(credits);
        auto session = denied.session(work);
        denied.boundary(session);
        auto p = denied.propose(session);
        require(bool(p.command), "declined transition proposal");
        const auto before = denied.host.snapshot();
        denied.host.horizontalGain = 10000;
        auto receipt = denied.host.submit(*p.command, denied.physical);
        session.acknowledge(receipt);
        require(receipt.status == ExecutionReceiptStatus::declined
                    && denied.host.snapshot().state == before.state
                    && denied.host.snapshot().owner == identity
                    && session.report().movementIndex == 0,
                "declined transition keeps prior body, phase and authority");
        denied.host.horizontalGain = 1;
        denied.stop(session);
    }
    {
        Fixture changed;
        WorkBudget work(credits);
        auto session = changed.session(work);
        changed.boundary(session);
        auto p = changed.propose(session);
        auto receipt = changed.host.submit(*p.command, changed.physical);
        receipt.problem = {ExecutionIssue::movementFailure, MovementStatus::callbackFailure};
        session.acknowledge(receipt);
        require(session.report().movementIndex == 1
                    && session.report().phase == ExecutionPhase::needsInterruption,
                "applied effects precede subsequent problem");
        changed.stop(session);
    }
    {
        Fixture competing;
        WorkBudget work(credits);
        auto owned = competing.session(work);
        competing.boundary(owned);
        const auto before = competing.host.snapshot();
        auto request = MovementRequest{before.state, competing.goal, {1}, 2};
        auto plan = prepareMovement(*competing.model,
                                    request,
                                    competing.world,
                                    {1 << 16, 1e-7, 1e-7},
                                    work,
                                    competing.memory);
        require(plan.candidate.has_value(), "competitor prepared");
        MovementExecution other(competing.model,
                                *plan.candidate,
                                competing.world,
                                {1e-6, 1e-6, 1e-6, .125, 1 << 16},
                                {90, 2},
                                work,
                                competing.memory);
        auto stale = before;
        stale.owner.reset();
        auto claim = other.propose(stale, .125);
        require(bool(claim.command), "competing claim");
        auto receipt = competing.host.submit(*claim.command, competing.physical);
        other.acknowledge(receipt);
        require(receipt.status == ExecutionReceiptStatus::declined
                    && competing.host.snapshot().owner == identity,
                "no writer can enter the intermediate endpoint");
        competing.finish(owned);
    }
    Fixture empty;
    WorkBudget work(credits);
    std::array<MovementPhase, 0> none;
    auto prepared =
        MovementSequenceBuilder().phases(none).checks({0, 0, 0}).limits({0, 0, 0}).prepare(
            {empty.initial, empty.initial, {1}},
            empty.world,
            nullptr,
            {91, 1},
            empty.preparation,
            empty.memory);
    MovementExecution zero(std::move(prepared.sequence),
                           empty.world,
                           nullptr,
                           {0, 0, 0, 1, 0},
                           {0, 0, 0},
                           {91, 2},
                           work,
                           empty.memory);
    const auto done = empty.propose(zero);
    require(!done.command && done.update.report.phase == ExecutionPhase::completed
                && empty.host.appliedCommands == 0,
            "zero motion requires actual equal observed state, no effects");
    MovementExecution invalid(
        {}, empty.world, nullptr, {0, 0, 0, 1, 0}, {0, 0, 0}, {91, 3}, work, empty.memory);
    require(empty.propose(invalid).update.report.problem.issue == ExecutionIssue::invalidInput,
            "null sequence explicitly invalid");
}
void junctions() {
    for (double step : {.125, .1}) {
        Fixture f;
        WorkBudget nav(credits);
        auto e = f.session(nav);
        f.finish(e, step);
    }
    {
        Fixture mixed;
        WorkBudget work(credits);
        mixed.model = MovementBuilder(demo::jumping({20, 40, 20, 10}, {1, 2, 0}, 12, 12))
                          .build({85, 1})
                          .model;
        auto composed = mixed.session(work);
        mixed.finish(composed);
        require(
            mixed.host.normalContacts == 1,
            "intermediate gravity transfer applies landing impulse while retaining sequence authority");
    }
    Fixture f;
    WorkBudget nav(credits);
    auto e = f.session(nav);
    f.boundary(e);
    f.host.impulse({1e-8, 0, 0});
    const auto actual = f.host.snapshot();
    auto transition = f.propose(e);
    require(transition.command && transition.command->candidate().request().initial == actual.state,
            "junction candidate revalidated from actual complete state");
    require(transition.command->candidate().request().initial != f.queries.middle,
            "no predicted-state snap");
    auto receipt = f.host.submit(*transition.command, f.physical);
    e.acknowledge(receipt);
    f.finish(e);
    require(e.report().peakPreparationBytes > 0, "junction preparation scratch is observable");
    Fixture collision;
    collision.world.physics.obstacles.push_back(
        *Aabb::fromCorners({5, -1, .200000001}, {6, 1, .3}));
    WorkBudget work(credits);
    auto blocked = collision.session(work);
    collision.boundary(blocked);
    // An actual shifted state accepted by observation tolerance can still be
    // refused by the full-body validator: no curve reuse without preparation.
    collision.host.impulse({0, 0, 1e-8});
    auto denied = collision.propose(blocked);
    require(!denied.command && denied.update.report.problem.refusal == MovementRefusal::collision,
            "fresh junction validation catches changed body path");
    require(collision.host.snapshot().owner == identity,
            "preparation failure retains physical authority");
}
void observations() {
    {
        Fixture f;
        WorkBudget nav(credits);
        auto e = f.session(nav);
        ++f.second->version.revision;
        auto denied = f.propose(e);
        require(!denied.command && denied.update.report.problem.movement == MovementStatus::stale
                    && f.host.appliedCommands == 0,
                "all models validated before initial effects");
    }
    {
        Fixture f;
        WorkBudget nav(credits);
        auto e = f.session(nav);
        f.boundary(e);
        ++f.second->version.revision;
        auto denied = f.propose(e);
        require(!denied.command && denied.update.report.problem.movement == MovementStatus::stale,
                "future model checked at admission");
        f.stop(e);
    }
    {
        Fixture f;
        WorkBudget nav(credits);
        auto e = f.session(nav);
        f.boundary(e);
        ++f.queries.version.revision;
        auto denied = f.propose(e);
        require(!denied.command && denied.update.report.problem.movement == MovementStatus::stale,
                "query revisions checked during execution");
        f.stop(e);
    }
    {
        Fixture f;
        WorkBudget nav(credits);
        auto e = f.session(nav);
        f.boundary(e);
        ++f.world.physics.version.revision;
        auto denied = f.propose(e);
        require(!denied.command && denied.update.report.problem.movement == MovementStatus::stale,
                "world revision checked before transition");
        f.stop(e);
    }
    {
        Fixture f;
        WorkBudget nav(credits);
        auto e = f.session(nav);
        f.boundary(e);
        f.host.impulse({.1, 0, 0});
        auto denied = f.propose(e);
        require(!denied.command && denied.update.report.problem.issue == ExecutionIssue::deviation,
                "large junction drift explicitly stopped");
        f.stop(e);
    }
    {
        Fixture f;
        WorkBudget nav(credits);
        auto e = f.session(nav);
        f.boundary(e);
        auto old = f.host.snapshot();
        --old.version;
        require(!e.propose(old, .125).command
                    && e.report().problem.issue == ExecutionIssue::staleObservation,
                "old version never advances junction");
        f.stop(e);
    }
}
void interruptions() {
    for (unsigned when = 0; when < 4; ++when) {
        Fixture f;
        WorkBudget nav(credits);
        auto e = f.session(nav);
        if (when == 0) {
            e.requestInterruption();
            require(e.report().phase == ExecutionPhase::interrupted && f.host.appliedCommands == 0,
                    "cancel before admission has no effects");
            continue;
        }
        f.boundary(e);
        if (when == 2) {
            auto p = f.propose(e);
            require(p.command && p.command->kind() == MovementCommandKind::transition,
                    "transition pending");
            auto receipt = f.host.submit(*p.command, f.physical);
            e.requestInterruption();
            require(!f.propose(e).command, "wait for transition outcome before stopping");
            e.acknowledge(receipt);
        }
        if (when == 3)
            f.apply(e);
        f.stop(e);
    }
}
std::uint64_t measured() {
    Fixture f;
    WorkBudget nav(credits);
    auto e = f.session(nav);
    f.finish(e);
    return nav.used();
}
void resources() {
    const auto required = measured();
    {
        Fixture f;
        WorkBudget nav(required);
        auto e = f.session(nav);
        f.finish(e);
        require(nav.used() == required, "exact cumulative sequence grant");
    }
    {
        Fixture f;
        WorkBudget nav(required - 1);
        auto e = f.session(nav);
        for (unsigned tick = 0; tick < 100 && e.report().phase != ExecutionPhase::failed
                                && e.report().phase != ExecutionPhase::needsInterruption;
             ++tick)
            f.apply(e);
        require(e.report().phase != ExecutionPhase::completed
                    && e.report().problem.movement == MovementStatus::workLimit,
                "one credit short never publishes sequence success");
    }
    {
        Fixture f;
        WorkBudget nav(credits);
        auto e = f.session(nav);
        f.boundary(e);
        require(nav.consume(nav.limit() - nav.used()), "consume remaining grant");
        auto p = f.propose(e);
        require(!p.command && p.update.report.problem.movement == MovementStatus::workLimit,
                "exhausted junction does not renew work");
        f.stop(e);
    }
    for (bool refuse : {false, true}) {
        Fixture f;
        WorkBudget nav(credits);
        {
            auto e = f.session(
                nav, refuse ? MovementChecks{1 << 16, 1e-7, 1e-7} : MovementChecks{0, 1e-7, 1e-7});
            f.boundary(e);
            f.memory.refuse = refuse;
            auto p = f.propose(e);
            f.memory.refuse = false;
            require(!p.command
                        && p.update.report.problem.movement
                               == (refuse ? MovementStatus::allocationFailure
                                          : MovementStatus::memoryLimit),
                    "explicit junction scratch/allocation caps");
            f.stop(e);
        }
        require(f.memory.live == 0, "sequence and temporary memory released");
    }
    std::printf("sequence execution phases=2 work=%llu execution_bytes=%zu\n",
                static_cast<unsigned long long>(required),
                sizeof(MovementExecution));
}
void profile(unsigned count) {
    require(count > 0, "positive independent trials");
    std::uint64_t work{}, physics{}, steps{};
    for (unsigned i = 0; i < count; ++i) {
        Fixture f;
        WorkBudget nav(credits);
        auto e = f.session(nav);
        f.finish(e);
        work += nav.used();
        physics += f.physics.used();
        steps += f.host.physicsSteps;
    }
    std::printf(
        "sequence authority trials=%u phases=%llu navigation=%llu physics=%llu physical_steps=%llu\n",
        count,
        2ULL * count,
        static_cast<unsigned long long>(work),
        static_cast<unsigned long long>(physics),
        static_cast<unsigned long long>(steps));
}
}
int main(int argc, char** argv) {
    try {
        require(argc >= 2, "one sequence execution category");
        const std::string_view category = argv[1];
        if (category == "profile") {
            require(argc == 3, "profile count");
            unsigned count{};
            const std::string_view text = argv[2];
            auto p = std::from_chars(text.data(), text.data() + text.size(), count);
            require(p.ec == std::errc{} && p.ptr == text.data() + text.size(), "count syntax");
            profile(count);
            return 0;
        }
        require(argc == 2, "no extra category arguments");
        if (category == "protocol")
            protocol();
        else if (category == "junctions")
            junctions();
        else if (category == "observations")
            observations();
        else if (category == "interruptions")
            interruptions();
        else if (category == "resources")
            resources();
        else
            throw std::runtime_error("unknown category");
        std::printf("sequence execution %s: passed\n", argv[1]);
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "sequence execution: %s\n", error.what());
        return 1;
    }
}
