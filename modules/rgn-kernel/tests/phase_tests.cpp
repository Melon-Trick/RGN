// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/movement/movement_sequence.h>
#include <rgn/movement/movement_builder.h>
#include <rgn/navigation/execution.h>
#include "support/box_world.h"
#include "support/tracking_resource.h"
#include "simulation/movement_descriptions.h"
#include "simulation/scene_world.h"
#include <array>
#include <cstdio>
#include <charconv>
#include <functional>
#include <limits>
#include <string_view>

namespace {
using namespace rgn;
namespace demo = studio::simulation::demonstration;
using Memory = rgn_tests::TrackingResource;
constexpr std::uint64_t credits = 1000000;
constexpr MovementSequenceLimits caps{32, 1 << 20, 1 << 20};
void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
MovementState state(Vec3 p, Vec3 v = {}) {
    return {p, v, {}, 0};
}
struct Queries final : MovementEndpointQueries {
    SourceRevision version{51, 1};
    std::vector<MovementState> values;
    std::vector<std::size_t> phases;
    std::vector<double> times;
    std::vector<MovementState> starts;
    std::function<std::optional<MovementEndpointResult>(
        MovementEndpointQuery, const MovementEndpointContext&, WorkContext&)>
        hook;
    SourceRevision revision() const noexcept override {
        return version;
    }
    MovementEndpointResult resolve(MovementEndpointQuery id,
                                   const MovementEndpointContext& phase,
                                   WorkContext& context) override {
        if (hook)
            if (auto result = hook(id, phase, context))
                return *result;
        if (!context.work.consume(1))
            return {MovementStatus::workLimit, MovementRefusal::none, {}};
        phases.push_back(phase.phase);
        times.push_back(phase.elapsed);
        starts.push_back(phase.initial);
        require(phase.sequence.body.value == 1 && phase.duration > 0,
                "query context body/duration");
        if (id.value >= values.size())
            return {MovementStatus::unsupported, MovementRefusal::capability, {}};
        return {MovementStatus::ready,
                MovementRefusal::none,
                values[static_cast<std::size_t>(id.value)]};
    }
};
struct Fixture {
    Memory memory;
    rgn_tests::BoxWorld world;
    Queries queries;
    MovementSequenceRequest request{state({0, 0, 0}, {1, 0, 0}), state({6, 2, 4}), {1}};
    std::shared_ptr<const MovementModel> model =
        MovementBuilder(demo::dashing({20, 40, 20, 10}, {1, 2, 4})).build({52, 1}).model;
    std::array<MovementPhase, 3> phases{{{model, MovementEndpointQuery{0}, 2},
                                         {model, MovementEndpointQuery{1}, 1},
                                         {model, {}, 2}}};
    Fixture() {
        queries.values = {state({2, 0, 0}, {1, .5, 0}), state({3, 2, 0}, {0, 1, 1})};
    }
    MovementSequenceBuilder builder(MovementSequenceLimits limits = caps) {
        return MovementSequenceBuilder()
            .phases(phases)
            .checks({1 << 18, 1e-7, 1e-7})
            .limits(limits);
    }
    MovementSequencePreparation prepare(WorkBudget& work, MovementSequenceLimits limits = caps) {
        return builder(limits).prepare(request, world, &queries, {53, 1}, work, memory);
    }
};
void expect(const MovementSequencePreparation& result,
            MovementStatus status,
            MovementRefusal refusal = MovementRefusal::none) {
    require(result.status == status && result.refusal == refusal, "typed sequence refusal");
    require(bool(result.sequence) == (status == MovementStatus::ready),
            "whole sequence publication only");
}
void composition() {
    for (const auto tiny : {std::ldexp(1., -53), std::numeric_limits<double>::denorm_min()}) {
        Fixture priced;
        WorkBudget work(credits);
        const std::array costs{1., tiny, tiny};
        for (std::size_t i = 0; i < costs.size(); ++i)
            priced.phases[i].model =
                MovementBuilder(demo::dashing({20, 40, 20, 10}, {0, costs[i], 0}))
                    .build({152, i + 1})
                    .model;
        auto prepared = priced.prepare(work);
        expect(prepared, MovementStatus::ready);
        const auto expected =
            tiny == std::numeric_limits<double>::denorm_min() ? 1. : std::nextafter(1., 2.);
        require(prepared.sequence->cost() == expected && prepared.sequence->duration() == 5,
                "phase objective sums exactly while physical chronology is unchanged");
    }
    Fixture f;
    WorkBudget work(credits);
    auto prepared = f.prepare(work);
    expect(prepared, MovementStatus::ready);
    const auto& sequence = *prepared.sequence;
    require(sequence.duration() == 5 && sequence.cost() == 11 && sequence.phases().size() == 3,
            "composed duration/objective");
    require(sequence.revision() == SourceRevision{53, 1}
                && sequence.sourceRevision() == f.world.revision()
                && sequence.queryRevision() == f.queries.revision(),
            "complete provenance");
    const auto phases = sequence.phases();
    require(phases.front().candidate.request().initial == f.request.initial
                && phases.back().candidate.request().terminal == f.request.terminal,
            "exact complete outer states");
    for (std::size_t i = 1; i < phases.size(); ++i)
        require(phases[i - 1].candidate.request().terminal == phases[i].candidate.request().initial
                    && phases[i - 1].end == phases[i].begin,
                "no junction reset, support/velocity/hostState all preserved");
    require(f.queries.phases == std::vector<std::size_t>{0, 1}
                && f.queries.times == std::vector<double>{0, 2}
                && f.queries.starts[1] == f.queries.values[0],
            "queries receive derived state/time, opaque zero ID valid");
    auto preserved = phases.front().model;
    f.phases = {};
    f.model.reset();
    require(phases.front().model == preserved,
            "prepared result retains profile model independently of phase array");
    const auto& phase = phases[1];
    const auto sample =
        sampleMovement(*phase.model, phase.candidate, .5, f.world, 0, work, f.memory);
    require(sample.status == MovementStatus::ready && sample.sample.position.finite(),
            "prepared phase uses existing sampler");
    std::array<MovementPhase, 0> empty;
    auto zero = MovementSequenceBuilder().phases(empty).checks({0, 0, 0}).limits({0, 0, 0});
    const auto already = zero.prepare(
        {f.request.initial, f.request.initial, {1}}, f.world, nullptr, {54, 1}, work, f.memory);
    expect(already, MovementStatus::ready);
    require(already.sequence->phases().empty() && already.sequence->duration() == 0
                && already.sequence->cost() == 0,
            "empty declaration only for exact unchanged full state");
    expect(zero.prepare(f.request, f.world, nullptr, {54, 2}, work, f.memory),
           MovementStatus::refused,
           MovementRefusal::endpoint);
    expect(MovementSequenceBuilder().prepare(f.request, f.world, nullptr, {54, 3}, work, f.memory),
           MovementStatus::invalidSettings);
}
void queries() {
    {
        Fixture direct;
        WorkBudget budget(credits);
        direct.phases[0].target.reset();
        direct.phases[0].endpoint = direct.queries.values[0];
        direct.phases[1].target.reset();
        direct.phases[1].endpoint = direct.queries.values[1];
        auto prepared = direct.builder().prepare(
            direct.request, direct.world, nullptr, {55, 0}, budget, direct.memory);
        expect(prepared, MovementStatus::ready);
        require(!prepared.sequence->queryRevision(),
                "known endpoint data needs no artificial host query lifetime");
        direct.phases[0].target = MovementEndpointQuery{0};
        expect(direct.prepare(budget), MovementStatus::invalidSettings);
        direct.phases[0].target.reset();
        direct.phases[0].endpoint->position.x = std::numeric_limits<double>::infinity();
        expect(direct.prepare(budget), MovementStatus::invalidInput);
    }
    Fixture f;
    WorkBudget work(credits);
    auto builder = f.builder();
    expect(builder.prepare(f.request, f.world, nullptr, {55, 1}, work, f.memory),
           MovementStatus::unsupported,
           MovementRefusal::capability);
    f.queries.hook = [](auto, const auto&, auto&) -> std::optional<MovementEndpointResult> {
        return MovementEndpointResult{
            MovementStatus::missingData, MovementRefusal::none, state({99, 99, 99})};
    };
    expect(f.prepare(work), MovementStatus::missingData);
    f.queries.hook = [](auto, const auto&, auto&) -> std::optional<MovementEndpointResult> {
        return MovementEndpointResult{MovementStatus::ready, MovementRefusal::none, {}};
    };
    expect(f.prepare(work), MovementStatus::invalidInput);
    f.queries.hook = [](auto, const auto&, auto&) -> std::optional<MovementEndpointResult> {
        return MovementEndpointResult{
            MovementStatus::ready, MovementRefusal::collision, state({1, 0, 0})};
    };
    expect(f.prepare(work), MovementStatus::invalidInput);
    f.queries.hook = [](auto, const auto&, auto&) -> std::optional<MovementEndpointResult> {
        return MovementEndpointResult{static_cast<MovementStatus>(999), MovementRefusal::none, {}};
    };
    expect(f.prepare(work), MovementStatus::invalidInput);
    f.queries.hook = [](auto, const auto&, auto&) -> std::optional<MovementEndpointResult> {
        return MovementEndpointResult{MovementStatus::ready,
                                      MovementRefusal::none,
                                      state({std::numeric_limits<double>::quiet_NaN(), 0, 0})};
    };
    expect(f.prepare(work), MovementStatus::invalidInput);
    f.queries.hook = {};
    f.queries.values[0].hostState = 9;
    expect(f.prepare(work), MovementStatus::unsupported, MovementRefusal::capability);
    f.queries.values[0].hostState = 0;
    f.queries.values[0].support = MovementSupport{2};
    expect(f.prepare(work), MovementStatus::refused, MovementRefusal::support);
    f.queries.values[0].support.reset();
    f.phases.back().target = MovementEndpointQuery{0};
    expect(f.prepare(work), MovementStatus::refused, MovementRefusal::endpoint);
    f.phases.back().target.reset();
    f.world.obstacles = {*Aabb::fromCorners({2.4, -2, -1}, {2.6, 4, 2})};
    const auto collision = f.prepare(work);
    expect(collision, MovementStatus::refused, MovementRefusal::collision);
    require(collision.statistics.preparedPhases == 1,
            "later body collision never publishes earlier valid phases");
}
struct MutableModel final : MovementModel {
    std::shared_ptr<const MovementModel> base;
    SourceRevision version{60, 1};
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
void validity() {
    Fixture f;
    WorkBudget work(credits);
    f.queries.hook = [&](auto, const auto&, auto&) -> std::optional<MovementEndpointResult> {
        ++f.world.version.revision;
        return {};
    };
    expect(f.prepare(work), MovementStatus::stale);
    f.queries.hook = [&](auto, const auto&, auto&) -> std::optional<MovementEndpointResult> {
        ++f.queries.version.revision;
        return {};
    };
    expect(f.prepare(work), MovementStatus::stale);
    f.queries.hook = [](auto, const auto&, auto&) -> std::optional<MovementEndpointResult> {
        throw std::runtime_error("query");
    };
    expect(f.prepare(work), MovementStatus::callbackFailure);
    f.queries.hook = [](auto, const auto&, auto&) -> std::optional<MovementEndpointResult> {
        throw std::bad_alloc();
    };
    expect(f.prepare(work), MovementStatus::allocationFailure);
    auto recursive = f.builder();
    f.queries.hook =
        [&](auto, const auto&, auto& context) -> std::optional<MovementEndpointResult> {
        static_cast<void>(recursive.prepare(
            f.request, f.world, &f.queries, {61, 2}, context.work, context.memory));
        return {};
    };
    expect(recursive.prepare(f.request, f.world, &f.queries, {61, 1}, work, f.memory),
           MovementStatus::invalidInput);
    f.queries.hook = {};
    auto model = std::make_shared<MutableModel>(f.model);
    f.phases[0].model = model;
    f.world.hook =
        [&](const MovementCandidate& candidate, auto&, auto&) -> std::optional<MovementBodyCheck> {
        if (candidate.modelRevision() != model->version)
            ++model->version.revision;
        return {};
    };
    expect(f.prepare(work), MovementStatus::stale);
    f.world.hook = {};
    f.phases[0].duration = 0;
    expect(f.prepare(work), MovementStatus::invalidSettings);
    f.phases[0].duration = 2;
    f.queries.hook = [](auto, const auto&, auto& context) -> std::optional<MovementEndpointResult> {
        static_cast<void>(context.work.consume(context.work.limit()));
        return {};
    };
    expect(f.prepare(work), MovementStatus::workLimit);
}
void resources() {
    Fixture f;
    WorkBudget work(credits);
    auto result = f.prepare(work);
    expect(result, MovementStatus::ready);
    const auto measured = result.statistics;
    const auto allocations = f.memory.allocations;
    require(f.memory.live == measured.residentBytes && measured.peakScratchBytes > 0
                && measured.controlBytes > 0,
            "separate retained/scratch/fixed control accounting");
    result.sequence.reset();
    require(f.memory.live == 0, "all phase/snapshot memory released");
    WorkBudget exact(measured.work);
    expect(f.prepare(exact), MovementStatus::ready);
    expect(f.prepare(exact), MovementStatus::workLimit);
    WorkBudget oneLess(measured.work - 1);
    expect(f.prepare(oneLess), MovementStatus::workLimit);
    expect(f.prepare(work, {2, 1 << 20, 1 << 20}), MovementStatus::phaseLimit);
    expect(f.prepare(work, {32, 0, 1 << 20}), MovementStatus::memoryLimit);
    expect(f.prepare(work, {32, 1 << 20, 0}), MovementStatus::memoryLimit);
    f.memory.refuse = true;
    expect(f.prepare(work), MovementStatus::allocationFailure);
    f.memory.refuse = false;
    require(f.memory.live == 0, "failed allocations reclaim retained and scratch");
    for (std::size_t failure = 0; failure < allocations; ++failure) {
        Fixture injected;
        injected.memory.successfulLimit = failure;
        WorkBudget budget(credits);
        const auto attempt = injected.prepare(budget);
        expect(attempt, MovementStatus::allocationFailure);
        require(injected.memory.live == 0,
                "every allocation refusal leaves no retained partial sequence");
    }
    f.queries.hook = [](auto, const auto&, auto& context) -> std::optional<MovementEndpointResult> {
        try {
            std::pmr::vector<int> temporary(&context.memory);
            temporary.resize(1 << 20);
        } catch (const std::bad_alloc&) {}
        return {};
    };
    expect(f.prepare(work), MovementStatus::memoryLimit);
    f.queries.hook = {};
    f.phases[0].duration = std::numeric_limits<double>::infinity();
    expect(f.prepare(work), MovementStatus::invalidSettings);
    rgn_tests::BoxWorld empty;
    Memory memory;
    const auto same = state({0, 0, 0});
    auto stationary =
        MovementBuilder(demo::dashing({0, 0, 0, 1e301}, {0, 0, 0})).build({65, 1}).model;
    const std::array<MovementPhase, 2> tooLong{{{stationary, {}, 1e300}, {stationary, {}, 1}}};
    auto timing = MovementSequenceBuilder().phases(tooLong).checks({0, 0, 0}).limits(caps);
    expect(timing.prepare({same, same, {1}}, empty, nullptr, {65, 2}, work, memory),
           MovementStatus::numericRange);
    auto costly =
        MovementBuilder(demo::dashing({0, 0, 0, 10}, {0, std::numeric_limits<double>::max(), 0}))
            .build({65, 3})
            .model;
    const std::array<MovementPhase, 2> tooCostly{{{costly, {}, 1}, {costly, {}, 1}}};
    auto costing = MovementSequenceBuilder().phases(tooCostly).checks({0, 0, 0}).limits(caps);
    expect(costing.prepare({same, same, {1}}, empty, nullptr, {65, 4}, work, memory),
           MovementStatus::numericRange);
    std::printf(
        "sequence phases=%zu work=%llu retained=%zu peak-retained=%zu scratch=%zu control=%zu allocations=%zu\n",
        measured.preparedPhases,
        static_cast<unsigned long long>(measured.work),
        measured.residentBytes,
        measured.peakRetainedBytes,
        measured.peakScratchBytes,
        measured.controlBytes,
        allocations);
}
struct Applied {
    std::uint64_t navigation, physics, steps;
    std::size_t retained, scratch, control;
    double cost;
};
Applied integration(bool verbose = true) {
    using namespace studio::simulation;
    SceneWorld world({{1}, {70, 1}, {0, -10, 0}, {.2, .5, .2}, true, 0, 20}, {{-1, 10, -2, 2}});
    const MovementState first{{0, 0, 0}, {}, MovementSupport{1}, 0},
        middle{{4, 0, 0}, {}, MovementSupport{1}, 0}, last{{8, 0, 0}, {}, MovementSupport{1}, 0};
    auto transfer =
        MovementBuilder(demo::jumping({10, 20, 20, 10}, {1, 2, 0}, 12, 12)).build({71, 1}).model;
    auto controlled =
        MovementBuilder(demo::walking({10, 20, 20, 10}, {1, 2, 0})).build({72, 1}).model;
    const std::array<MovementPhase, 2> phases{
        {{transfer, MovementEndpointQuery{0}, 2}, {controlled, {}, 2}}};
    Queries queries;
    queries.values = {middle};
    Memory memory;
    WorkBudget navigation(credits);
    auto prepared = MovementSequenceBuilder()
                        .phases(phases)
                        .checks({1 << 18, 1e-7, 1e-7})
                        .limits(caps)
                        .prepare({first, last, {1}}, world, &queries, {73, 1}, navigation, memory);
    expect(prepared, MovementStatus::ready);
    ForceHost host(world,
                   world,
                   {1},
                   first,
                   {2, 1000, 20, 20, 1e-7, 1e-7, 1e-7, 1 << 16, ForceConstraint::support, 1e-7});
    WorkBudget physics(credits);
    WorkContext physical{physics, memory};
    bool aerial = false;
    // Existing protocol/force integrator, sequentially admitted only at exact
    // stationary junctions. No new atomic multi-phase authority is claimed.
    const MovementExecutionSettings executionSettings{1e-7, 1e-7, 1e-7, .1, 1 << 16};
    for (std::size_t index = 0; index < prepared.sequence->phases().size(); ++index) {
        const auto& phase = prepared.sequence->phases()[index];
        require(host.snapshot().state == phase.candidate.request().initial,
                "actual junction, no predicted-state write");
        MovementExecution execution(phase.model,
                                    phase.candidate,
                                    world,
                                    executionSettings,
                                    {74, index + 1},
                                    navigation,
                                    memory);
        for (unsigned tick = 0;
             tick < 1000 && execution.report().phase != ExecutionPhase::completed;
             ++tick) {
            const auto command = execution.propose(host.observe({1}, physical), .1);
            require(bool(command.command), "phase command");
            const auto receipt = host.submit(*command.command, physical);
            require(receipt.status == ExecutionReceiptStatus::applied, "physical phase receipt");
            execution.acknowledge(receipt);
            aerial = aerial || host.snapshot().state.position.y > 0;
        }
        require(execution.report().phase == ExecutionPhase::completed && !host.snapshot().owner,
                "observed phase termination");
    }
    if (verbose) {
        std::printf(
            "sequence observed phases=2 time=%.17g physics_steps=%llu normal_contacts=%llu\n",
            host.snapshot().time,
            static_cast<unsigned long long>(host.physicsSteps),
            static_cast<unsigned long long>(host.normalContacts));
        std::printf(
            "sequence final state_equal=%d aerial=%d position=(%.17g,%.17g,%.17g) velocity=(%.17g,%.17g,%.17g)\n",
            host.snapshot().state == last,
            aerial,
            host.snapshot().state.position.x,
            host.snapshot().state.position.y,
            host.snapshot().state.position.z,
            host.snapshot().state.velocity.x,
            host.snapshot().state.velocity.y,
            host.snapshot().state.velocity.z);
    }
    require(aerial && host.snapshot().state == last
                && std::abs(host.snapshot().time - prepared.sequence->duration())
                       <= executionSettings.timeTolerance
                && host.normalContacts == 1,
            "two different declared motions applied by real forces");
    return {navigation.used(),
            physics.used(),
            host.physicsSteps,
            prepared.statistics.residentBytes,
            prepared.statistics.peakScratchBytes,
            prepared.statistics.controlBytes,
            prepared.sequence->cost()};
}
void profile(unsigned repetitions) {
    require(repetitions > 0, "positive phase profile repetitions");
    std::uint64_t navigation{}, physics{}, steps{};
    double costs{};
    Applied last{};
    for (unsigned i = 0; i < repetitions; ++i) {
        last = integration(false);
        navigation += last.navigation;
        physics += last.physics;
        steps += last.steps;
        costs += last.cost;
    }
    std::printf(
        "phase profile simulations=%u phases=%llu physics_steps=%llu navigation=%llu physics=%llu cost=%.17g retained=%zu scratch=%zu control=%zu\n",
        repetitions,
        2ULL * repetitions,
        static_cast<unsigned long long>(steps),
        static_cast<unsigned long long>(navigation),
        static_cast<unsigned long long>(physics),
        costs,
        last.retained,
        last.scratch,
        last.control);
}
} // namespace
int main(int argc, char** argv) {
    try {
        require(argc >= 2, "one phase category");
        const std::string_view category = argv[1];
        if (category == "profile") {
            require(argc == 3, "profile repetitions");
            unsigned count{};
            const std::string_view value = argv[2];
            const auto parsed = std::from_chars(value.data(), value.data() + value.size(), count);
            require(parsed.ec == std::errc{} && parsed.ptr == value.data() + value.size(),
                    "profile count syntax");
            profile(count);
            return 0;
        }
        require(argc == 2, "no extra category arguments");
        if (category == "composition")
            composition();
        else if (category == "queries")
            queries();
        else if (category == "validity")
            validity();
        else if (category == "resources")
            resources();
        else if (category == "integration")
            integration();
        else
            throw std::runtime_error("unknown category");
        std::printf("phases %s: passed\n", argv[1]);
        return 0;
    } catch (const std::exception& e) {
        std::fprintf(stderr, "phases: %s\n", e.what());
        return 1;
    }
}
