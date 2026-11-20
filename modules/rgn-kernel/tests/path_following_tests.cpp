// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/navigation/path_following.h>
#include "simulation/scene_world.h"
#include "simulation/movement_descriptions.h"
#include "support/tracking_resource.h"
#include <algorithm>
#include <array>
#include <charconv>
#include <cstdio>
#include <functional>
#include <limits>

namespace {
using namespace rgn;
using namespace rgn::studio::simulation;
namespace demo = rgn::studio::simulation::demonstration;
constexpr std::uint64_t credits = 1000000;
void require(bool b, const char* message) {
    if (!b)
        throw std::runtime_error(message);
}
bool near(Vec3 a, Vec3 b) {
    return (a - b).length() < 1e-10;
}
struct Memory final : std::pmr::memory_resource {
    rgn_tests::TrackingResource data;
    bool armed{};
    std::function<void()> retirement;
    void* do_allocate(std::size_t n, std::size_t a) override {
        return data.allocate(n, a);
    }
    void do_deallocate(void* p, std::size_t n, std::size_t a) override {
        data.deallocate(p, n, a);
        if (armed && retirement) {
            armed = false;
            retirement();
        }
    }
    bool do_is_equal(const std::pmr::memory_resource& other) const noexcept override {
        return &other == this;
    }
};
struct Model final : MovementModel {
    SourceRevision version{91, 1};
    std::shared_ptr<const MovementModel> base;
    std::function<void(const MovementRequest&, WorkContext&)> hook;
    bool priority{};
    SourceRevision revision() const noexcept override {
        return version;
    }
    MovementPrediction predict(const MovementRequest& r, Vec3 g, WorkContext& w) const override {
        if (hook)
            hook(r, w);
        auto result = base->predict(r, g, w);
        if (priority && r.terminal.velocity != Vec3{})
            ++result.program.priority;
        return result;
    }
    MovementSampleResult
    sample(const MovementCandidate& c, double t, WorkContext& w) const override {
        return base->sample(c, t, w);
    }
    MovementBoundsResult
    bounds(const MovementCandidate& c, double a, double b, WorkContext& w) const override {
        return base->bounds(c, a, b, w);
    }
};
struct World final : MovementWorld {
    SceneWorld& scene;
    std::function<std::optional<MovementBodyCheck>(const MovementCandidate&, WorkContext&)> hook;
    std::size_t validations{};
    explicit World(SceneWorld& s) : scene(s) {}
    SourceRevision revision() const noexcept override {
        return scene.revision();
    }
    Vec3 gravity() const noexcept override {
        return scene.gravity();
    }
    MovementBodyCheck
    validate(const MovementCandidate& c, MovementTrajectory& t, WorkContext& w) override {
        ++validations;
        if (hook) {
            auto result = hook(c, w);
            if (result)
                return *result;
        }
        return scene.validate(c, t, w);
    }
};
struct Fixture {
    Memory memory;
    bool flight;
    SceneWorld scene;
    World world;
    std::shared_ptr<SteeringRegistry> registry = std::make_shared<SteeringRegistry>();
    std::shared_ptr<Model> model = std::make_shared<Model>();
    std::vector<std::shared_ptr<const MovementModel>> permitted;
    std::vector<MovementState> states;
    std::vector<std::size_t> fixed;
    std::vector<double> weights{1, .5, 0};
    SteeringSettings steering{1, 2, 0, 1, 1, 65536};
    PathFollowingSettings settings{
        std::string(steeringAlgorithms::seek), 1, 100, 4, 4, 8, 8, 128, 65536};
    WorkBudget setup{credits}, physics{credits};
    WorkContext actual{physics, memory};
    ForceHost host;
    explicit Fixture(bool flying = false)
        : flight(flying),
          scene({{1}, {90, 1}, flying ? Vec3{} : Vec3{0, -10, 0}, {.1, .1, .1}, !flying, 0, 20},
                flying ? std::vector<Platform>{} : std::vector<Platform>{{-10, 10, -10, 10}}),
          world(scene), states{{{0, flying ? 2. : 0., 0},
                                {},
                                flying ? std::nullopt : std::optional{MovementSupport{1}},
                                0},
                               {{2, flying ? 2. : 0., 0},
                                {},
                                flying ? std::nullopt : std::optional{MovementSupport{1}},
                                0},
                               {{2, flying ? 3. : 0., 2},
                                {},
                                flying ? std::nullopt : std::optional{MovementSupport{1}},
                                0},
                               {{4, flying ? 2. : 0., 2},
                                {},
                                flying ? std::nullopt : std::optional{MovementSupport{1}},
                                0}},
          host(scene,
               scene,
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
        scene.domain = Aabb::fromCorners({-10, -2, -10}, {10, 10, 10});
        model->base = MovementBuilder(flying ? demo::flying({20, 40, 20, 10}, {1, 1, 0}, 100)
                                             : demo::walking({20, 40, 20, 10}, {1, 1, 0}))
                          .build({92, 1})
                          .model;
        require(bool(model->base), "host declarative model");
        permitted = {model};
    }
    std::unique_ptr<MovementSequence> guide() {
        std::vector<MovementPhase> phases;
        for (std::size_t i = 1; i < states.size(); ++i)
            phases.push_back({model, {}, 2, states[i]});
        auto result =
            MovementSequenceBuilder()
                .phases(phases)
                .checks({65536, 1e-7, 1e-7})
                .limits({32, 1 << 18, 1 << 18})
                .prepare(
                    {states.front(), states.back(), {1}}, world, nullptr, {93, 1}, setup, memory);
        require(result.sequence && result.status == MovementStatus::ready,
                "canonical prepared guide");
        return std::move(result.sequence);
    }
    PathFollowingBuilder builder(const MovementSequence& g) {
        return PathFollowingBuilder()
            .steering(registry, steering)
            .settings(settings)
            .permissions({{94, 1}, g.revision(), permitted, fixed})
            .weights(weights)
            .checks({65536, 1e-7, 1e-7});
    }
    std::shared_ptr<const PathFollowingPolicy> policy(const MovementSequence& g) {
        auto result = builder(g).build(g, world, {95, 1}, 65536, setup, memory);
        require(result.status == MovementStatus::ready && result.policy, "native data builder");
        return std::move(result.policy);
    }
    PathFollowingEvaluation evaluate(const PathFollowingPolicy& p,
                                     const MovementSequence& g,
                                     WorkBudget& work,
                                     std::size_t phase = 0,
                                     bool adjustable = true) {
        WorkContext context{work, memory};
        return p.evaluate({g, host.snapshot(), phase, adjustable}, context);
    }
    MovementExecution execution(std::unique_ptr<MovementSequence> g,
                                std::shared_ptr<const MovementPhasePolicy> p,
                                WorkBudget& work) {
        return MovementExecution(std::move(g),
                                 world,
                                 nullptr,
                                 {1e-6, 1e-6, 1e-6, .125, 65536},
                                 {1 << 18, 1e-7, 1e-7},
                                 {96, 1},
                                 work,
                                 memory,
                                 std::move(p));
    }
    ExecutionProposal propose(MovementExecution& e) {
        return e.propose(host.observe({1}, actual), .125);
    }
    void tick(MovementExecution& e) {
        const auto p = propose(e);
        require(bool(p.command), "physical command");
        const auto receipt = host.submit(*p.command, actual);
        require(receipt.status == ExecutionReceiptStatus::applied,
                "independently integrated forces");
        e.acknowledge(receipt);
    }
    void finish(MovementExecution& e) {
        for (unsigned i = 0; i < 2000 && e.report().phase != ExecutionPhase::completed; ++i)
            tick(e);
        require(e.report().phase == ExecutionPhase::completed && !host.snapshot().owner
                    && near(host.snapshot().state.position, states.back().position)
                    && near(host.snapshot().state.velocity, states.back().velocity),
                "full observed final state and release");
    }
    void boundary(MovementExecution& e) {
        for (unsigned i = 0; i < 100 && e.report().movementElapsed < 2; ++i)
            tick(e);
        require(e.report().movementElapsed == 2 && host.snapshot().owner,
                "owned observed intermediate waypoint");
    }
    void stop(MovementExecution& e) {
        e.requestInterruption();
        const auto p = propose(e);
        require(p.command && p.command->kind() == MovementCommandKind::interrupt,
                "real interruption command");
        e.acknowledge(host.submit(*p.command, actual));
        for (unsigned i = 0; i < 1000 && host.stopping(); ++i)
            host.safetyTick(.125, actual);
        e.acknowledge(host.reconcile(p.command->execution(), p.command->sequence(), actual));
        require(e.report().phase == ExecutionPhase::interrupted && !host.snapshot().owner,
                "stop observed before release");
    }
};
void adaptiveTargets() {
    Fixture fixture;
    fixture.states[2].position = {4, 0, 0};
    fixture.states[3].position = {6, 0, 0};
    auto guide = fixture.guide();
    const auto manual = fixture.policy(*guide);
    fixture.settings.adaptive = AdaptiveFollowingSettings{.25, 1, 1};
    const auto adaptive = fixture.policy(*guide);
    auto observation = fixture.host.snapshot();
    const auto evaluate = [&](const PathFollowingPolicy& policy) {
        WorkBudget work(credits);
        WorkContext context{work, fixture.memory};
        return policy.evaluate({*guide, observation, 0, true}, context);
    };
    for (const auto [speed, distance] :
         {std::pair{0., .25}, std::pair{.75, .75}, std::pair{2., 1.}}) {
        observation.state.velocity = {speed, 0, 0};
        const auto fixed = evaluate(*manual);
        const auto selected = evaluate(*adaptive);
        require(fixed.targetPoint == Vec3{3, 0, 0}
                    && selected.targetPoint == Vec3{2 + distance, 0, 0}
                    && selected.target.endpoint.status == MovementStatus::ready,
                "speed-dependent look-ahead honors its floor and cap");
        for (int frame = 0; frame != 3; ++frame) {
            const auto repeated = evaluate(*adaptive);
            require(repeated.targetPoint == selected.targetPoint
                        && repeated.target.endpoint.state == selected.target.endpoint.state
                        && repeated.statistics.work == selected.statistics.work,
                    "same physical observation produces the same result after any display frame");
        }
    }
    require(fixture.host.snapshot().time == observation.time && !fixture.host.snapshot().owner,
            "evaluation applies no motion");
}
void adaptiveCorner() {
    for (bool enabled : {false, true}) {
        Fixture fixture;
        fixture.scene.physics.obstacles = {*Aabb::fromCorners({.5, -.3, -.27}, {1.6, .3, -.22}),
                                           *Aabb::fromCorners({.5, -.3, .22}, {1.6, .3, .27})};
        if (enabled)
            fixture.settings.adaptive = AdaptiveFollowingSettings{.25, 1, .125};
        auto guide = fixture.guide();
        const auto policy = fixture.policy(*guide);
        WorkBudget probe(credits);
        const auto selected = fixture.evaluate(*policy, *guide, probe);
        require(selected.target.endpoint.status == MovementStatus::ready && selected.preference
                    && selected.targetPoint
                    && selected.target.endpoint.state->position == fixture.states[1].position,
                "an admitted trial keeps the mandatory position on the corner");
        const auto speed = selected.preference->length();
        require(enabled ? speed > 0 && speed < .5 : std::abs(speed - 1) < 1e-10,
                "bend regulates the preferred speed only when selected");
        WorkBudget work(credits);
        auto execution = fixture.execution(std::move(guide), policy, work);
        double peakDeviation{};
        std::size_t sampledPhase{}, lateralCrossings{};
        int previousSide{};
        for (unsigned step = 0;
             step < 2000 && execution.report().phase != ExecutionPhase::completed;
             ++step) {
            const auto phase = execution.report().movementIndex;
            require(phase + 1 < fixture.states.size(), "observation belongs to a guide phase");
            fixture.tick(execution);
            const auto position = fixture.host.snapshot().state.position;
            if (sampledPhase != phase) {
                sampledPhase = phase;
                previousSide = 0;
            }
            const auto phaseStart = fixture.states[phase].position;
            const auto direction = *(fixture.states[phase + 1].position - phaseStart).unit();
            const auto lateral = cross(direction, position - phaseStart).y;
            // Count changes of side within one phase, ignoring the model's
            // position tolerance around its guide line.
            if (std::abs(lateral) > 1e-7) {
                const int side = lateral > 0 ? 1 : -1;
                if (previousSide && previousSide != side)
                    ++lateralCrossings;
                previousSide = side;
            }
            auto deviation = std::numeric_limits<double>::infinity();
            for (std::size_t i = 1; i < fixture.states.size(); ++i) {
                const auto start = fixture.states[i - 1].position;
                const auto segment = fixture.states[i].position - start;
                const auto fraction =
                    std::clamp(dot(position - start, segment) / dot(segment, segment), 0., 1.);
                deviation = std::min(deviation, (position - (start + segment * fraction)).length());
            }
            peakDeviation = std::max(peakDeviation, deviation);
        }
        require(execution.report().phase == ExecutionPhase::completed
                    && near(fixture.host.snapshot().state.position, fixture.states.back().position)
                    && !fixture.host.snapshot().owner,
                "both modes finish with an observed release at the same goal");
        require(selected.statistics.attempts == (enabled ? 1 : 2),
                "the full fixed preference strikes a wall and the automatic preference fits");
        std::printf(
            "following mode=%s preferred_speed=%.9f attempts=%zu deviation=%.9f lateral_crossings=%zu decision_work=%llu decision_peak=%zu execution_work=%llu arrival_time=%.9f\n",
            enabled ? "adaptive" : "fixed",
            speed,
            selected.statistics.attempts,
            peakDeviation,
            lateralCrossings,
            static_cast<unsigned long long>(selected.statistics.work),
            selected.statistics.peakBytes,
            static_cast<unsigned long long>(work.used()),
            fixture.host.snapshot().time);
    }
}
void adaptiveResources() {
    Fixture fixture;
    auto guide = fixture.guide();
    fixture.settings.adaptive = AdaptiveFollowingSettings{2, 1, 1};
    const auto invalid = fixture.builder(*guide).build(
        *guide, fixture.world, {95, 1}, 65536, fixture.setup, fixture.memory);
    require(invalid.status == MovementStatus::invalidSettings && !invalid.policy,
            "a floor above the cap fails before publication");
    fixture.settings.adaptive = AdaptiveFollowingSettings{.25, 1, 1};
    fixture.fixed = {1};
    const auto policy = fixture.policy(*guide);
    WorkBudget ready(credits);
    const auto locked = fixture.evaluate(*policy, *guide, ready);
    require(locked.target.endpoint.status == MovementStatus::ready && !locked.targetPoint
                && locked.target.endpoint.state == fixture.states[1],
            "the policy cannot rewrite a fixed junction");
    WorkBudget exhausted(0);
    const auto refused = fixture.evaluate(*policy, *guide, exhausted);
    require(refused.target.endpoint.status == MovementStatus::workLimit
                && !refused.target.endpoint.state && !refused.preference,
            "exhaustion cannot publish the guide or a preference");
    auto stale = fixture.host.snapshot();
    ++stale.source.revision;
    WorkContext context{ready, fixture.memory};
    const auto outdated = policy->evaluate({*guide, stale, 0, true}, context);
    require(outdated.target.endpoint.status == MovementStatus::stale
                && !outdated.target.endpoint.state,
            "the policy refuses a stale physical observation");
}
void selection() {
    for (auto failure :
         {SteeringStatus::incompatibleInterval, SteeringStatus::undefinedDirection}) {
        Fixture f;
        f.settings.strategy = "host.range-refusal";
        require(f.registry->add(
                    f.settings.strategy,
                    [failure](auto&, auto&, auto&) { return SteeringVelocity{failure, {}}; }),
                "typed range refusal extension");
        auto guide = f.guide();
        auto policy = f.policy(*guide);
        const auto before = f.host.snapshot();
        WorkBudget work(credits);
        const auto refused = f.evaluate(*policy, *guide, work);
        require(refused.target.endpoint.status
                        == (failure == SteeringStatus::incompatibleInterval
                                ? MovementStatus::invalidInput
                                : MovementStatus::unsupported)
                    && !refused.preference && f.host.snapshot().state == before.state
                    && f.host.snapshot().time == before.time && !f.host.snapshot().owner,
                "new typed steering refusals propagate without movement effects");
    }
    {
        Fixture f;
        auto guide = f.guide();
        f.settings.strategy = steeringAlgorithms::matchVelocity;
        const auto policy = f.policy(*guide);
        const auto before = f.host.snapshot();
        WorkBudget work(credits);
        const auto refused = f.evaluate(*policy, *guide, work);
        require(refused.target.endpoint.status == MovementStatus::unsupported && !refused.preference
                    && f.host.snapshot().state == before.state
                    && f.host.snapshot().time == before.time,
                "a position-only guide never invents target velocity for a kinematic strategy");
    }
    {
        Fixture f;
        auto g = f.guide();
        auto p = f.policy(*g);
        WorkBudget work(credits);
        const auto r = f.evaluate(*p, *g, work);
        require(r.target.endpoint.status == MovementStatus::ready && r.targetPoint
                    && near(*r.targetPoint, {2, 0, 1}) && r.statistics.scannedPhases == 1
                    && r.statistics.selectedWeight == 1 && r.statistics.attempts == 1,
                "distance along ordered future segment, not nearest segment");
        require(near(*r.preference, *Vec3{2, 0, 1}.unit())
                    && g->phases()[0].candidate.request().terminal.velocity == Vec3{},
                "registry preference without guide mutation");
    }
    for (unsigned mode = 0; mode < 4; ++mode) {
        Fixture f;
        auto g = f.guide();
        if (mode == 0)
            f.settings.lookAheadDistance = 0;
        if (mode == 1)
            f.settings.maximumLookAheadPhases = 0;
        if (mode == 2) {
            f.settings.lookAheadDistance = 100;
            f.settings.maximumLookAheadPhases = 1;
        }
        if (mode == 3) {
            f.settings.lookAheadDistance = 100;
            f.fixed = {2};
        }
        auto p = f.policy(*g);
        WorkBudget work(credits);
        const auto r = f.evaluate(*p, *g, work);
        require(r.target.endpoint.status == MovementStatus::ready && r.targetPoint
                    && near(*r.targetPoint, mode < 2 ? Vec3{2, 0, 0} : Vec3{2, 0, 2}),
                "zero/window/fixed junction bound look-ahead literally");
    }
    {
        Fixture f;
        f.states.push_back(f.states[0]);
        auto g = f.guide();
        auto p = f.policy(*g);
        WorkBudget work(credits);
        auto r = f.evaluate(*p, *g, work, 1);
        require(r.targetPoint && r.targetPoint->x > 2 && r.statistics.scannedPhases == 1,
                "loop/crossing uses observed ordinal, never globally nearest old branch");
    }
    for (bool permission : {false, true}) {
        Fixture f;
        if (permission)
            f.fixed = {1};
        else
            f.permitted = {};
        auto g = f.guide();
        auto p = f.policy(*g);
        WorkBudget work(credits);
        const auto r = f.evaluate(*p, *g, work);
        require(r.target.endpoint.status == MovementStatus::ready && !r.preference
                    && r.statistics.attempts == 0
                    && r.target.endpoint.state == g->phases()[0].candidate.request().terminal,
                "host model and junction consent required");
    }
    {
        Fixture f;
        auto other = std::make_shared<Model>();
        other->base = f.model->base;
        f.permitted = {other};
        auto g = f.guide();
        auto p = f.policy(*g);
        WorkBudget work(credits);
        require(!f.evaluate(*p, *g, work).preference,
                "identical model revision does not grant another object's permission");
    }
    {
        Fixture f;
        std::size_t calls{};
        require(f.registry->add("host.preference",
                                [&](const auto&, const auto&, auto&) {
                                    ++calls;
                                    return SteeringVelocity{SteeringStatus::ready, Vec3{.25, 0, 0}};
                                }),
                "extensible steering key");
        f.settings.strategy = "host.preference";
        auto g = f.guide();
        auto p = f.policy(*g);
        WorkBudget work(credits);
        const auto r = f.evaluate(*p, *g, work);
        require(calls == 1 && r.preference == Vec3{.25, 0, 0}
                    && r.target.endpoint.status == MovementStatus::ready,
                "following consumes configured registry strategy, no algorithm branch by key");
    }
}
SteeringProgram guideProgram(Fixture& f,
                             const SteeringRecipe& first,
                             const SteeringRecipe& last,
                             double speedThreshold) {
    const auto guards = SteeringGuardBuilder({1, 1, 1, 4096}, f.setup, f.memory)
                            .test({SteeringSupportCondition::any, speedThreshold})
                            .build();
    require(guards.guards.has_value(), "owned guide guards");
    auto program = SteeringProgramBuilder(*guards.guards, {2, 4096}, f.setup, f.memory)
                       .when(first)
                       .otherwise(last)
                       .build();
    require(program.program.has_value(), "owned guide program");
    return std::move(*program.program);
}
SteeringProgram guideProgram(Fixture& f, std::string_view primary, std::string_view fallback) {
    const auto first =
        SteeringRecipeBuilder({128, 4096}, f.setup, f.memory).linear(primary).build(*f.registry);
    const auto last =
        SteeringRecipeBuilder({128, 4096}, f.setup, f.memory).linear(fallback).build(*f.registry);
    require(first.recipe && last.recipe, "owned guide recipes");
    return guideProgram(f, *first.recipe, *last.recipe, .5);
}

void programJourney() {
    Fixture f;
    f.settings.strategy.clear();
    auto guide = f.guide();
    std::array<std::size_t, 2> choices{};
    for (std::size_t i = 0; i < choices.size(); ++i) {
        require(f.registry->add(i == 0 ? "host.low-speed" : "host.high-speed",
                                [&, i](const auto& input, const auto&, auto&) {
                                    ++choices[i];
                                    return SteeringVelocity{
                                        SteeringStatus::ready,
                                        (input.target - input.observed.position).unit()};
                                }),
                "host supplies a substitutable linear mode");
    }
    const auto build = [&] {
        auto program = guideProgram(f, "host.low-speed", "host.high-speed");
        return f.builder(*guide).program(program).build(
            *guide, f.world, {95, 1}, 65536, f.setup, f.memory);
    }();
    require(build.status == MovementStatus::ready && build.policy, "program admission");
    WorkBudget work(credits);
    const auto preference = f.evaluate(*build.policy, *guide, work);
    require(preference.statistics.selectedBranch == 0 && choices[0] == 1 && choices[1] == 0,
            "only the matching branch runs for a resting body");
    choices = {};
    auto execution = f.execution(std::move(guide), build.policy, work);
    f.finish(execution);
    require(choices[0] > 0 && choices[1] > 0,
            "the same execution switches branches on a later observation");
}

void programRefusals() {
    Fixture f;
    auto guide = f.guide();
    const auto program =
        guideProgram(f, steeringAlgorithms::matchVelocity, steeringAlgorithms::seek);
    auto builder = f.builder(*guide).program(program);
    require(builder.build(*guide, f.world, {95, 1}, 65536, f.setup, f.memory).status
                == MovementStatus::invalidSettings,
            "a fixed key and a program are mutually exclusive");
    f.settings.strategy.clear();
    WorkBudget empty(0);
    require(builder.build(*guide, f.world, {95, 1}, 65536, empty, f.memory).status
                == MovementStatus::workLimit,
            "program admission is charged");
    const auto admitted = builder.build(*guide, f.world, {95, 1}, 65536, f.setup, f.memory);
    require(admitted.policy && admitted.status == MovementStatus::ready,
            "position guide admission");
    WorkBudget work(credits);
    const auto refused = f.evaluate(*admitted.policy, *guide, work);
    require(refused.target.endpoint.status == MovementStatus::unsupported
                && refused.statistics.selectedBranch == 0 && !refused.preference,
            "missing target motion refuses the selected recipe without trying the fallback");

    f.fixed = {1};
    const auto fenced = f.builder(*guide).program(program).build(
        *guide, f.world, {95, 1}, 65536, f.setup, f.memory);
    require(fenced.policy && fenced.status == MovementStatus::ready, "fenced program admission");
    const auto retained = f.evaluate(*fenced.policy, *guide, work);
    require(retained.target.endpoint.status == MovementStatus::ready
                && !retained.statistics.selectedBranch && !retained.preference,
            "a fixed junction does not evaluate a steering branch");
}
enum class GuideSourceCase {
    ready,
    stale,
    wrongFrame,
    absent,
    work,
    revoke
};

class GuideSource final : public PathSteeringProgramSource {
public:
    SourceRevision frame() const noexcept override {
        return frame_;
    }
    void revoke() noexcept {
        ++frame_.revision;
    }
    PathSteeringRecipeObservation acquire(const PathSteeringRecipeQuery& query,
                                          const SteeringRecipe& recipe,
                                          WorkContext& work) override {
        require(query.branch < calls.size() && query.epoch.frame == frame_
                    && query.epoch.time == query.observed.time && query.duration == 2
                    && query.guidePoint.finite(),
                "branch callback receives the exact live epoch and bounded guide target");
        ++calls[query.branch];
        if (behavior == GuideSourceCase::work) {
            static_cast<void>(work.work.consume(work.work.limit() - work.work.used()));
            static_cast<void>(work.work.consume(1));
        }
        SteeringTargetMotion motion{{.125, 0, 0},
                                    frame_,
                                    {201, query.observed.version},
                                    query.epoch.time,
                                    query.epoch.time + query.duration};
        if (behavior == GuideSourceCase::wrongFrame)
            ++motion.frame.revision;
        SteeringComposition composition{.target = {query.guidePoint}};
        if (recipe.axes().tangential) {
            composition.tangentNormal = Vec3{0, 1, 0};
            composition.target.motion = &motion;
            composition.terminalSpeedLimit = .8;
        }
        auto binding = behavior == GuideSourceCase::absent
                           ? SteeringRecipeBinding{SteeringStatus::missingRegionCandidate, {}, 0}
                           : recipe.bind(composition, work.work);
        if (behavior == GuideSourceCase::revoke)
            revoke();
        return {std::move(binding),
                query.observed.body,
                query.observed.source,
                query.observed.version + (behavior == GuideSourceCase::stale),
                query.epoch};
    }
    GuideSourceCase behavior{GuideSourceCase::ready};
    std::array<std::size_t, 2> calls{};

private:
    SourceRevision frame_{200, 1};
};

SteeringProgram observedProgram(Fixture& f) {
    f.settings.strategy.clear();
    f.steering.maximumTerms = 2;
    f.steering.range = SteeringRangeSettings{0, .25, 10, 2};
    f.steering.tangential = SteeringTangentialSettings{.2};
    const auto first = SteeringRecipeBuilder({128, 4096}, f.setup, f.memory)
                           .radial(steeringAlgorithms::maintainRange)
                           .tangential(steeringAlgorithms::strafe)
                           .build(*f.registry);
    const auto last = SteeringRecipeBuilder({128, 4096}, f.setup, f.memory)
                          .linear(steeringAlgorithms::seek)
                          .build(*f.registry);
    require(first.recipe && last.recipe, "translation axes and fallback");
    return guideProgram(f, *first.recipe, *last.recipe, .25);
}

void observedProgramJourney() {
    Fixture f;
    auto guide = f.guide();
    const auto program = observedProgram(f);
    require(f.builder(*guide)
                    .program(program)
                    .build(*guide, f.world, {95, 1}, 65536, f.setup, f.memory)
                    .status
                == MovementStatus::unsupported,
            "a guide point alone cannot realize the multi-axis recipe");
    auto source = std::make_shared<GuideSource>();
    std::weak_ptr<GuideSource> lifetime = source;
    const auto built = f.builder(*guide).program(program).programSource(source).build(
        *guide, f.world, {95, 1}, 65536, f.setup, f.memory);
    require(built.policy && built.status == MovementStatus::ready
                && source->calls == std::array<std::size_t, 2>{},
            "admission retains metadata without querying any branch");
    source.reset();
    WorkBudget work(credits);
    const auto proposal = f.evaluate(*built.policy, *guide, work);
    require(proposal.target.endpoint.state && proposal.preference
                && proposal.statistics.selectedBranch == 0,
            "multi-axis preference produces a prepared endpoint");
    const auto selectedVelocity = proposal.target.endpoint.state->velocity;
    require(selectedVelocity.length() <= .8 && selectedVelocity.length() > .25,
            "the proposed junction stays within the declared cap and changes branch");
    auto execution = f.execution(std::move(guide), built.policy, work);
    f.boundary(execution);
    require(near(f.host.snapshot().state.velocity, selectedVelocity),
            "the host observes the regulated multi-axis endpoint");
    f.finish(execution);
    const auto retained = lifetime.lock();
    require(retained && retained->calls[0] > 0 && retained->calls[1] > 0,
            "both branches acquire only their own inputs in the same physical journey");
}

void observedProgramRefusals() {
    for (const auto behavior : {GuideSourceCase::stale,
                                GuideSourceCase::wrongFrame,
                                GuideSourceCase::absent,
                                GuideSourceCase::work,
                                GuideSourceCase::revoke}) {
        Fixture f;
        auto guide = f.guide();
        const auto program = observedProgram(f);
        auto source = std::make_shared<GuideSource>();
        const auto built = f.builder(*guide).program(program).programSource(source).build(
            *guide, f.world, {95, 1}, 65536, f.setup, f.memory);
        require(built.policy && built.status == MovementStatus::ready, "host source admission");
        source->behavior = behavior;
        WorkBudget work(credits);
        const auto result = f.evaluate(*built.policy, *guide, work);
        const auto status = behavior == GuideSourceCase::work         ? MovementStatus::workLimit
                            : behavior == GuideSourceCase::absent     ? MovementStatus::missingData
                            : behavior == GuideSourceCase::wrongFrame ? MovementStatus::invalidInput
                                                                      : MovementStatus::stale;
        require(result.target.endpoint.status == status && result.statistics.selectedBranch == 0
                    && source->calls == std::array<std::size_t, 2>{1, 0}
                    && !f.host.snapshot().owner,
                "selected host refusal cannot publish, fall back or acquire the body");
    }
    Fixture f;
    auto guide = f.guide();
    const auto program = observedProgram(f);
    auto source = std::make_shared<GuideSource>();
    f.fixed = {1};
    const auto built = f.builder(*guide).program(program).programSource(source).build(
        *guide, f.world, {95, 1}, 65536, f.setup, f.memory);
    require(built.policy && built.status == MovementStatus::ready, "admit source with fence");
    WorkBudget work(credits);
    const auto result = f.evaluate(*built.policy, *guide, work);
    require(result.target.endpoint.status == MovementStatus::ready
                && !result.statistics.selectedBranch
                && source->calls == std::array<std::size_t, 2>{},
            "fixed junction stays independent of observation acquisition");
}
void observedProgramPublication() {
    Fixture f;
    auto guide = f.guide();
    const auto program = observedProgram(f);
    auto source = std::make_shared<GuideSource>();
    const auto built = f.builder(*guide).program(program).programSource(source).build(
        *guide, f.world, {95, 1}, 65536, f.setup, f.memory);
    require(built.policy && built.status == MovementStatus::ready, "host source admission");
    std::size_t preparations{};
    f.world.hook = [&](const MovementCandidate&, WorkContext&) {
        // The first two checks certify the candidate and its next junction.
        // Revoke during the actual command preparation, after policy evaluation.
        if (++preparations == 3)
            source->revoke();
        return std::optional<MovementBodyCheck>{};
    };
    WorkBudget work(credits);
    auto execution = f.execution(std::move(guide), built.policy, work);
    const auto result = f.propose(execution);
    require(preparations == 3 && !result.command
                && result.update.report.problem.movement == MovementStatus::stale
                && !f.host.snapshot().owner,
            "final physical validation detects revoked preference data before publication");
}
struct Metrics {
    std::uint64_t navigation{}, physics{}, steps{};
    std::size_t peak{};
};
Metrics journeys() {
    Metrics total;
    for (bool flight : {false, true})
        for (unsigned route = 0; route < 3; ++route) {
            Fixture f(flight);
            if (route == 1) {
                f.states[2].position = {1, flight ? 3. : 0., .25};
                f.states[3].position = {-1, flight ? 2. : 0., 2};
            }
            if (route == 2) {
                f.states[2].position = {0, flight ? 3. : 0., 0};
                f.states[3].position = {2, flight ? 2. : 0., -2};
            }
            auto g = f.guide();
            auto p = f.policy(*g);
            WorkBudget work(credits);
            auto e = f.execution(std::move(g), p, work);
            f.boundary(e);
            require(f.host.snapshot().state.velocity.length() > 0,
                    "curved route retains nonzero observed waypoint velocity");
            f.finish(e);
            total.navigation += work.used();
            total.physics += f.physics.used();
            total.steps += f.host.physicsSteps;
            total.peak = std::max(total.peak, f.memory.data.peak);
        }
    return total;
}
void physics() {
    static_cast<void>(journeys());
    {
        Fixture f;
        f.scene.physics.obstacles.push_back(*Aabb::fromCorners({.5, -.3, -.27}, {1.6, .3, -.22}));
        auto g = f.guide();
        auto p = f.policy(*g);
        WorkBudget work(credits);
        const auto r = f.evaluate(*p, *g, work);
        require(
            r.target.endpoint.status == MovementStatus::ready && r.statistics.attempts == 2
                && r.statistics.selectedWeight == .5,
            "whole BODY collision rejects full preference despite clear endpoint and original guide");
        auto e = f.execution(std::move(g), p, work);
        f.finish(e);
    }
    {
        Fixture f;
        auto g = f.guide();
        auto p = f.policy(*g);
        f.world.hook = [&](const auto& c, auto&) -> std::optional<MovementBodyCheck> {
            if (c.request().initial.position == f.states[1].position
                && c.request().initial.velocity.length() > .6)
                return f.scene.physics.answer(MovementStatus::refused,
                                              MovementRefusal::acceleration);
            return {};
        };
        WorkBudget work(credits);
        const auto r = f.evaluate(*p, *g, work);
        require(r.target.endpoint.status == MovementStatus::ready && r.statistics.attempts == 2
                    && r.statistics.selectedWeight == .5,
                "reject locally valid velocity when NEXT phase is not physically viable");
        auto e = f.execution(std::move(g), p, work);
        f.finish(e);
    }
    {
        Fixture f;
        f.weights = {1};
        auto g = f.guide();
        auto p = f.policy(*g);
        f.world.hook = [&](const auto&, auto&) -> std::optional<MovementBodyCheck> {
            return f.scene.physics.answer(MovementStatus::refused, MovementRefusal::collision);
        };
        WorkBudget work(credits);
        const auto r = f.evaluate(*p, *g, work);
        require(r.target.endpoint.status == MovementStatus::refused
                    && r.target.endpoint.refusal == MovementRefusal::collision
                    && r.statistics.attempts == 1 && !r.target.endpoint.state,
                "no implicit guide candidate after configured list exhaustion");
    }
    {
        Fixture f;
        f.settings.maximumPhaseCost = 0;
        auto g = f.guide();
        auto p = f.policy(*g);
        WorkBudget work(credits);
        auto e = f.execution(std::move(g), p, work);
        require(!f.propose(e).command && e.report().problem.movement == MovementStatus::refused
                    && !f.host.snapshot().owner,
                "absolute per-phase cost cap enforced without actuation");
    }
    {
        Fixture f;
        f.model->base = MovementBuilder(demo::jumping({20, 40, 20, 10}, {1, 1, 0}, 12, 12))
                            .build({92, 1})
                            .model;
        auto g = f.guide();
        auto p = f.policy(*g);
        WorkBudget work(credits);
        const auto r = f.evaluate(*p, *g, work);
        require(r.target.endpoint.status == MovementStatus::ready && !r.preference
                    && r.statistics.attempts == 0,
                "host impulse semantics cannot be steered away");
        auto e = f.execution(std::move(g), p, work);
        f.finish(e);
    }
}
void authority() {
    {
        Fixture f;
        auto g = f.guide();
        auto p = f.policy(*g);
        WorkBudget work(credits);
        auto e = f.execution(std::move(g), p, work);
        const auto first = f.propose(e);
        require(bool(first.command), "initial native following command");
        auto receipt = f.host.submit(*first.command, f.actual);
        e.acknowledge(
            {receipt.execution, receipt.sequence, ExecutionReceiptStatus::unknown, {}, {}});
        const auto used = work.used();
        require(!f.propose(e).command && work.used() == used,
                "unknown receipt blocks all selection and preparation");
        e.acknowledge(receipt);
        f.boundary(e);
        f.scene.physics.version = {90, 2};
        require(!f.propose(e).command && e.report().phase == ExecutionPhase::needsInterruption,
                "world changes retain engaged authority for interruption");
        f.stop(e);
    }
    for (unsigned fault = 0; fault < 4; ++fault) {
        Fixture f;
        auto g = f.guide();
        auto p = f.policy(*g);
        WorkBudget work(credits);
        auto e = f.execution(std::move(g), p, work);
        f.model->hook = [&](const auto&, auto&) {
            if (fault == 0)
                e.requestInterruption();
            if (fault == 1)
                f.propose(e);
            if (fault == 2)
                f.model->version = {91, 2};
            if (fault == 3)
                throw std::runtime_error("model fault");
        };
        require(!f.propose(e).command && !f.host.snapshot().owner,
                "cancel/reentry/stale/exception never actuates");
    }
    {
        Fixture f;
        auto g = f.guide();
        auto p = f.policy(*g);
        WorkBudget work(credits);
        f.model->priority = true;
        const auto r = f.evaluate(*p, *g, work);
        require(r.target.endpoint.status == MovementStatus::invalidInput
                    && r.statistics.attempts == 1,
                "semantic violation is fatal, never hidden by another candidate");
    }
}
void resources() {
    Fixture f;
    auto g = f.guide();
    auto p = f.policy(*g);
    WorkBudget all(credits);
    const auto live = f.memory.data.live;
    auto baseline = f.evaluate(*p, *g, all);
    require(baseline.target.endpoint.status == MovementStatus::ready && f.memory.data.live == live,
            "evaluation releases all scratch");
    for (std::uint64_t cap = 0; cap < all.used(); ++cap) {
        WorkBudget work(cap);
        const auto r = f.evaluate(*p, *g, work);
        require(r.target.endpoint.status == MovementStatus::workLimit && !r.target.endpoint.state
                    && f.memory.data.live == live,
                "each insufficient cumulative grant refuses and leaks nothing");
    }
    {
        WorkBudget work(all.used());
        require(f.evaluate(*p, *g, work).target.endpoint.status == MovementStatus::ready
                    && work.used() == all.used(),
                "exact grant succeeds");
    }
    for (unsigned fault = 0; fault < 4; ++fault) {
        Fixture q;
        if (fault == 0)
            q.settings.maximumScratchBytes = 0;
        auto guide = q.guide();
        auto policy = q.policy(*guide);
        const auto retained = q.memory.data.live;
        WorkBudget work(credits);
        if (fault == 1)
            q.memory.data.refuse = true;
        if (fault >= 2)
            q.model->hook = [&](const auto&, auto& c) {
                std::pmr::vector<int> v(&c.memory);
                v.resize(8);
                q.memory.armed = true;
                q.memory.retirement = [&] {
                    if (fault == 2)
                        q.scene.physics.version = {90, 2};
                    else
                        q.model->version = {91, 2};
                };
            };
        const auto r = q.evaluate(*policy, *guide, work);
        q.memory.data.refuse = false;
        require(r.target.endpoint.status
                        == (fault == 0   ? MovementStatus::memoryLimit
                            : fault == 1 ? MovementStatus::allocationFailure
                                         : MovementStatus::stale)
                    && !r.target.endpoint.state && q.memory.data.live == retained,
                "scratch/upstream/retirement epochs refuse without leaks");
    }
    for (std::size_t limit : {std::size_t{0}, std::size_t{128}}) {
        WorkBudget work(credits);
        auto result = f.builder(*g).build(*g, f.world, {95, 1}, limit, work, f.memory);
        require(result.status == MovementStatus::memoryLimit && !result.policy
                    && f.memory.data.live == live,
                "construction byte quota bounds all new retained allocation");
    }
    {
        const auto before = f.memory.data.allocations;
        WorkBudget work(credits);
        auto result = f.builder(*g).build(*g, f.world, {95, 1}, 65536, work, f.memory);
        const auto allocations = f.memory.data.allocations - before, required = work.used();
        require(result.policy && allocations > 0, "construction allocation/work baseline");
        result.policy.reset();
        for (std::size_t i = 0; i < allocations; ++i) {
            f.memory.data.successfulLimit = f.memory.data.allocations + i;
            WorkBudget grant(credits);
            auto failed = f.builder(*g).build(*g, f.world, {95, 1}, 65536, grant, f.memory);
            f.memory.data.successfulLimit = std::numeric_limits<std::size_t>::max();
            require(failed.status == MovementStatus::allocationFailure && !failed.policy
                        && f.memory.data.live == live,
                    "every constructor allocation failure releases payload and quota owner");
        }
        for (std::uint64_t cap = 0; cap < required; ++cap) {
            WorkBudget grant(cap);
            auto failed = f.builder(*g).build(*g, f.world, {95, 1}, 65536, grant, f.memory);
            require(failed.status == MovementStatus::workLimit && !failed.policy
                        && f.memory.data.live == live,
                    "each insufficient setup grant refuses atomically");
        }
    }
    for (bool ignoredAllocation : {false, true}) {
        Fixture q;
        auto guide = q.guide();
        auto policy = q.policy(*guide);
        WorkBudget grant(credits);
        q.model->hook = [&](const auto&, auto& c) {
            if (ignoredAllocation) {
                try {
                    std::pmr::vector<int> excess(&c.memory);
                    excess.resize(1 << 20);
                } catch (const std::bad_alloc&) {}
            } else
                static_cast<void>(c.work.consume(credits));
        };
        const auto r = q.evaluate(*policy, *guide, grant);
        require(
            r.target.endpoint.status
                    == (ignoredAllocation ? MovementStatus::memoryLimit : MovementStatus::workLimit)
                && r.statistics.attempts == 1 && !r.target.endpoint.state,
            "swallowed budget/allocation failure stays fatal, never starts next candidate");
    }
    for (unsigned invalid = 0; invalid < 6; ++invalid) {
        Fixture q;
        auto guide = q.guide();
        if (invalid == 0)
            q.weights = {.5, .5};
        if (invalid == 1)
            q.weights = {0, 1};
        if (invalid == 2)
            q.weights = {std::numeric_limits<double>::quiet_NaN()};
        if (invalid == 3)
            q.settings.maximumCandidates = 0;
        if (invalid == 4)
            q.fixed = {2, 1};
        if (invalid == 5)
            q.settings.strategy = "unknown";
        WorkBudget work(credits);
        auto result = q.builder(*guide).build(*guide, q.world, {95, 1}, 65536, work, q.memory);
        require(result.status != MovementStatus::ready && !result.policy,
                "invalid setup/strategy never becomes silent behavior");
    }
}
void integration() {
    Fixture f(true);
    auto g = f.guide();
    auto p = f.policy(*g);
    std::weak_ptr<const SteeringRegistry> registry = f.registry;
    std::weak_ptr<const PathFollowingPolicy> life = p;
    require(p->inputRevision() == g->revision()
                && p->permissionsRevision() == SourceRevision{94, 1},
            "policy exposes exact input/permission provenance");
    f.registry.reset();
    f.settings.strategy.clear();
    f.weights.clear();
    f.fixed = {1};
    f.permitted = {};
    WorkBudget work(credits);
    {
        auto e = f.execution(std::move(g), p, work);
        p.reset();
        require(!life.expired() && !registry.expired(),
                "execution pins copied data and registry beyond host builder handles");
        f.finish(e);
    }
    require(life.expired() && registry.expired(), "owned data released with last policy handle");
    {
        Fixture alias;
        auto guide = alias.guide();
        std::shared_ptr<const SteeringRegistry> borrowed(std::shared_ptr<int>{},
                                                         alias.registry.get());
        WorkBudget setup(credits);
        auto result = alias.builder(*guide)
                          .steering(borrowed, alias.steering)
                          .build(*guide, alias.world, {95, 1}, 65536, setup, alias.memory);
        require(!result.policy && result.status == MovementStatus::invalidSettings,
                "alias without registry owner rejected");
    }
    {
        Fixture q;
        auto guide = q.guide();
        WorkBudget setup(credits);
        auto result = q.builder(*guide)
                          .permissions({{94, 1}, {93, 2}, q.permitted, {}})
                          .build(*guide, q.world, {95, 1}, 65536, setup, q.memory);
        require(!result.policy && result.status == MovementStatus::stale,
                "old permission ordinals cannot bind a new guide");
    }
    {
        Fixture q;
        auto guide = q.guide();
        auto policy = q.policy(*guide);
        WorkBudget work(credits);
        WorkContext context{work, q.memory};
        const auto end =
            policy->evaluate({*guide, q.host.snapshot(), guide->phases().size(), true}, context);
        require(end.target.endpoint.status == MovementStatus::invalidInput,
                "invalid progression ordinal refused without projection");
        const auto fixed = policy->evaluate(
            {*guide, q.host.snapshot(), guide->phases().size() - 1, true}, context);
        require(fixed.target.endpoint.status == MovementStatus::ready && !fixed.preference
                    && fixed.target.endpoint.state == guide->request().terminal,
                "final full endpoint fixed even if caller claims editable");
    }
}
void recovery() {
    for (const auto flight : {false, true}) {
        Fixture f(flight);
        f.settings.maximumRecoveryPhases = 2;
        auto guide = f.guide();
        auto policy = f.policy(*guide);
        WorkBudget work(credits);
        auto execution = f.execution(std::move(guide), std::move(policy), work);
        if (flight) {
            for (unsigned step = 0; step < 100 && !execution.report().recoveryNeeded; ++step) {
                const auto next = f.propose(execution);
                require(bool(next.command), "advance to the physical frontier");
                auto receipt = f.host.submit(*next.command, f.actual);
                require(receipt.status == ExecutionReceiptStatus::applied,
                        "host reached the frontier");
                if (next.command->phaseFinal()) {
                    f.host.impulse({0, 0, .25});
                    receipt.observation = f.host.snapshot();
                }
                execution.acknowledge(receipt);
            }
            require(execution.report().recoveryNeeded && execution.report().movementElapsed == 2,
                    "applied terminal effects and observed deviation are distinct facts");
        } else {
            f.boundary(execution);
            f.host.impulse({0, 0, .25});
        }
        const auto observed = f.host.snapshot();
        const auto used = work.used();
        const auto proposal = f.propose(execution);
        require(proposal.command && proposal.command->kind() == MovementCommandKind::transition
                    && proposal.command->candidate().request().initial == observed.state
                    && proposal.command->execution() == observed.owner
                    && proposal.update.report.movementIndex == 0
                    && proposal.update.report.recoveryNeeded,
                "physical lateral disturbance prepares a bridge under the retained owner");
        const auto command = *proposal.command;
        const auto receipt = f.host.submit(command, f.actual);
        require(receipt.status == ExecutionReceiptStatus::applied,
                "host physically accepts the bridge");
        auto unknown = receipt;
        unknown.status = ExecutionReceiptStatus::unknown;
        unknown.observation.reset();
        execution.acknowledge(unknown);
        require(!f.propose(execution).command && execution.report().movementIndex == 0
                    && execution.report().recoveryNeeded,
                "unknown bridge receipt keeps the previous cursor and blocks new commands");
        require(execution.acknowledge(receipt).event == ExecutionEvent::began
                    && execution.report().movementIndex == 1 && execution.report().elapsed == 2,
                "the applied bridge advances the same cursor at the original time");
        const auto preparation = work.used() - used;
        f.finish(execution);
        std::printf("guide recovery %s bridge_work=%llu peak_bytes=%zu\n",
                    flight ? "volume" : "ground",
                    static_cast<unsigned long long>(preparation),
                    execution.report().peakPreparationBytes);
    }
}

void recoveryWindow() {
    for (const auto blocked : {false, true}) {
        Fixture f;
        f.settings.maximumRecoveryPhases = 2;
        f.states[2].position = {4, 0, 0};
        f.states[3].position = {6, 0, 0};
        if (blocked)
            f.scene.physics.obstacles.push_back(*Aabb::fromCorners({5, 0, .4}, {5.3, 1, 1.1}));
        auto guide = f.guide();
        auto policy = f.policy(*guide);
        WorkBudget work(credits);
        auto execution = f.execution(std::move(guide), std::move(policy), work);
        f.boundary(execution);
        auto displaced = f.host.snapshot();
        ++displaced.version;
        displaced.state.position = {4.5, 0, 1};
        displaced.state.velocity = {};
        const auto proposal = execution.propose(displaced, .125);
        if (blocked) {
            require(!proposal.command
                        && proposal.update.report.problem.refusal == MovementRefusal::collision,
                    "the forward connector must clear the actual body sweep");
        } else {
            require(proposal.command
                        && proposal.command->candidate().request().initial == displaced.state
                        && proposal.command->candidate().request().terminal == f.states.back()
                        && proposal.command->candidate().request().duration == 4
                        && proposal.command->releasesAtPhaseEnd(),
                    "select a later endpoint without returning to the point already passed");
        }
    }
    Fixture f(true);
    f.settings.maximumRecoveryPhases = 2;
    auto guide = f.guide();
    auto policy = f.policy(*guide);
    WorkBudget work(credits);
    auto execution = f.execution(std::move(guide), std::move(policy), work);
    f.boundary(execution);
    f.host.impulse({0, 0, .25});
    const auto actual = f.host.snapshot().state;
    f.world.hook = [&](const MovementCandidate& candidate,
                       WorkContext&) -> std::optional<MovementBodyCheck> {
        // This host disallows stopping at the intermediate endpoint while
        // recovering from the perturbation. Its last endpoint remains available.
        if (candidate.request().initial == actual && candidate.request().terminal == f.states[2])
            return f.scene.physics.answer(MovementStatus::refused, MovementRefusal::capability);
        return {};
    };
    const auto proposal = f.propose(execution);
    require(proposal.command && proposal.command->candidate().request().duration == 4
                && proposal.command->candidate().request().terminal == f.states.back(),
            "a refused first target can reach a later endpoint under the same grant");
    const auto receipt = f.host.submit(*proposal.command, f.actual);
    require(receipt.status == ExecutionReceiptStatus::applied
                && execution.acknowledge(receipt).event == ExecutionEvent::began
                && execution.report().elapsed == 2 && execution.report().movementIndex == 2,
            "the observed transition installs a two-phase bridge at the original frontier");
    f.finish(execution);
    require(execution.report().elapsed == 6, "the bridge preserves the guide's terminal time");
}

void recoveryRefusals() {
    for (const auto refusal :
         {MovementStatus::refused, MovementStatus::stale, MovementStatus::workLimit}) {
        Fixture f;
        f.settings.maximumRecoveryPhases = 2;
        if (refusal == MovementStatus::refused)
            f.fixed = {1};
        auto guide = f.guide();
        auto policy = f.policy(*guide);
        WorkBudget work(credits);
        auto execution = f.execution(std::move(guide), std::move(policy), work);
        f.boundary(execution);
        if (refusal == MovementStatus::stale)
            ++f.model->version.revision;
        if (refusal == MovementStatus::workLimit)
            require(work.consume(work.limit() - work.used() - 2), "leave a partial scan grant");
        f.host.impulse({0, 0, .25});
        const auto proposed = f.propose(execution);
        require(!proposed.command && proposed.update.report.problem.movement == refusal
                    && proposed.update.report.movementIndex == 0 && f.host.snapshot().owner,
                "fixed junction, stale model or quota refuse without a new movement");
        f.stop(execution);
    }
}
}
int main(int argc, char** argv) {
    try {
        if (argc == 3 && std::string_view(argv[1]) == "profile") {
            std::size_t count{};
            const std::string_view s = argv[2];
            auto value = std::from_chars(s.data(), s.data() + s.size(), count);
            if (value.ec != std::errc{} || value.ptr != s.data() + s.size() || !count
                || count > 1000000)
                return 2;
            Metrics total;
            for (std::size_t i = 0; i < count; ++i) {
                auto m = journeys();
                total.navigation += m.navigation;
                total.physics += m.physics;
                total.steps += m.steps;
                total.peak = std::max(total.peak, m.peak);
            }
            std::printf("sets=%zu navigation=%llu physics=%llu ticks=%llu peak_pmr=%zu\n",
                        count,
                        static_cast<unsigned long long>(total.navigation),
                        static_cast<unsigned long long>(total.physics),
                        static_cast<unsigned long long>(total.steps),
                        total.peak);
            return 0;
        }
        if (argc != 2)
            return 2;
        const std::string_view category = argv[1];
        if (category == "selection")
            selection();
        else if (category == "adaptive-targets")
            adaptiveTargets();
        else if (category == "adaptive-corner")
            adaptiveCorner();
        else if (category == "adaptive-resources")
            adaptiveResources();
        else if (category == "program-journey")
            programJourney();
        else if (category == "program-refusals")
            programRefusals();
        else if (category == "program-observations-journey")
            observedProgramJourney();
        else if (category == "program-observations-refusals")
            observedProgramRefusals();
        else if (category == "program-observations-publication")
            observedProgramPublication();
        else if (category == "physics")
            physics();
        else if (category == "authority")
            authority();
        else if (category == "resources")
            resources();
        else if (category == "integration")
            integration();
        else if (category == "recovery")
            recovery();
        else if (category == "recovery-window")
            recoveryWindow();
        else if (category == "recovery-refusals")
            recoveryRefusals();
        else
            return 2;
        std::printf("path following %s passed\n", argv[1]);
        return 0;
    } catch (const std::exception& e) {
        std::fprintf(stderr, "path following: %s\n", e.what());
        return 1;
    }
}
