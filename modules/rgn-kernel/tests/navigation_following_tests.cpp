// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/navigation/navigation.h>
#include <rgn/navigation/coordination_permit.h>
#include <rgn/navigation/coordination_replay.h>
#include <rgn/motion/coordination.h>
#include <rgn/planning/coordination_schedule.h>
#include "simulation/scene_world.h"
#include "simulation/movement_descriptions.h"
#include "support/tracking_resource.h"
#include "support/volume_scene.h"
#include <array>
#include <charconv>
#include <cstdio>
#include <functional>
#include <limits>

namespace {
using namespace rgn;
using namespace rgn::studio::simulation;
namespace demo = rgn::studio::simulation::demonstration;
constexpr std::uint64_t credits = 100000000;
constexpr NavigationResolutionLimits limits{128, {16, 1024, 64, 1 << 20}, 8, 65536};
const std::array<double, 3> weights{1, .5, 0};
void require(bool b, const char* message) {
    if (!b)
        throw std::runtime_error(message);
}
struct Memory final : std::pmr::memory_resource {
    rgn_tests::TrackingResource tracked;
    std::function<void()> allocate, retire;
    bool armed{};
    void* do_allocate(std::size_t n, std::size_t a) override {
        if (armed && allocate) {
            armed = false;
            allocate();
        }
        return tracked.allocate(n, a);
    }
    void do_deallocate(void* p, std::size_t n, std::size_t a) override {
        tracked.deallocate(p, n, a);
        if (armed && retire) {
            armed = false;
            retire();
        }
    }
    bool do_is_equal(const std::pmr::memory_resource& r) const noexcept override {
        return &r == this;
    }
};
struct RetireAction {
    std::function<void()> action;
    ~RetireAction() {
        if (action)
            action();
    }
};
NavigationSettings settings(bool session = false) {
    NavigationSettings s{std::string(session ? searchAlgorithms::lpaStar : searchAlgorithms::aStar),
                         {512, 512, 1 << 23},
                         {1 << 18, 1e-7, 1e-7},
                         {512, 1 << 20, 1 << 20},
                         {1e-6, 1e-6, 1e-6, .125, 1 << 18},
                         1 << 20};
    s.incremental = NavigationIncrementalResources{1 << 20, 512};
    s.steering = SteeringSettings{.5, 1, 0, 1, 1, 65536};
    s.smoothing = SmoothingSettings{
        std::string(smoothingAlgorithms::greedyShortcut), 128, 32, 8, 32, 1 << 20, 1 << 20};
    s.following = NavigationFollowingSettings{
        {std::string(steeringAlgorithms::seek), 1, 1000, 8, 8, 32, 8, 128, 65536}, weights, 65536};
    return s;
}
NavigationConfiguration
config(const NavigationSettings& s, WorkBudget& work, std::pmr::memory_resource& memory) {
    auto result = NavigationConfigurationBuilder()
                      .common(s, {60, 1})
                      .requestPolicy({})
                      .resolve({61, 1}, limits, work, memory);
    require(bool(result.configuration), "owned effective following configuration");
    return std::move(*result.configuration);
}
NavigationConfiguration fluentConfig(const NavigationSettings& settings,
                                     WorkBudget& work,
                                     std::pmr::memory_resource& memory) {
    auto common = settings;
    common.following.reset();
    common.execution.recovery.reset();
    auto captured = NavigationConfigurationBuilder()
                        .common(common, {60, 1})
                        .requestPolicy({})
                        .capture({8192, 16, 32, 32, 64, 1 << 20}, work, memory);
    require(bool(captured.input), "fluent following common input");
    NavigationProfileBuilder builder(
        *captured.input, {63, 1}, {61, 1}, {4096, 0, 65536, 8}, work, memory);
    auto parameters = settings.following->selection;
    parameters.strategy.clear();
    parameters.adaptive.reset();
    auto chain = builder.following(parameters, settings.following->maximumPolicyBytes)
                     .linear(settings.following->selection.strategy)
                     .weights(settings.following->weights)
                     .guideRecovery(settings.following->selection.maximumRecoveryPhases);
    if (settings.following->oriented)
        chain.axes(*settings.following->oriented);
    if (settings.following->selection.adaptive)
        chain.adaptive(*settings.following->selection.adaptive);
    if (settings.execution.recovery) {
        auto execution = settings.execution;
        execution.recovery.reset();
        builder.execution(execution).recovery(*settings.execution.recovery).end();
    }
    auto result = builder.build(limits, work, memory);
    require(bool(result.profile), "fluent following physical profile");
    return std::move(result.profile->configuration);
}
struct Chain final : MovementSource {
    std::array<MovementState, 5> states{{{{0, 2, 0}, {}, {}, 0},
                                         {{2, 2, 0}, {}, {}, 0},
                                         {{2, 2, 2}, {}, {}, 0},
                                         {{4, 2, 2}, {}, {}, 0},
                                         {{6, 2, 4}, {}, {}, 0}}};
    std::shared_ptr<const MovementModel> model;
    explicit Chain(bool ground = false,
                   bool vertical = false,
                   std::shared_ptr<const MovementModel> selected = {})
        : model(selected ? std::move(selected)
                         : MovementBuilder(ground ? demo::walking({20, 40, 20, 10}, {1, 1, 0})
                                                  : demo::flying({20, 40, 20, 10}, {1, 1, 0}, 100))
                               .build({20, 1})
                               .model) {
        if (ground) {
            for (auto& state : states) {
                state.position.y = 0;
                state.support = MovementSupport{1};
            }
        } else if (vertical)
            states[2].position.y = 3;
    }
    SourceRevision revision() const noexcept override {
        return {22, 1};
    }
    MovementNodeResult state(SearchState id, WorkContext& w) override {
        if (!w.work.consume(1))
            return {SearchSourceStatus::workLimit, {}};
        return id.value < states.size()
                   ? MovementNodeResult{SearchSourceStatus::ready, states[id.value]}
                   : MovementNodeResult{SearchSourceStatus::invalid, {}};
    }
    MovementLookup describe(SearchAction id, WorkContext& w) override {
        if (!w.work.consume(1))
            return {SearchSourceStatus::workLimit, {}};
        if (id.value >= states.size() - 1)
            return {SearchSourceStatus::invalid, {}};
        return {SearchSourceStatus::ready,
                MovementTransition{{id.value},
                                   {id.value + 1},
                                   id,
                                   model,
                                   {states[id.value], states[id.value + 1], {1}, 2}}};
    }
    SearchSourceStatus
    expand(SearchState id, MovementTransitionSink& sink, WorkContext& w) override {
        if (id.value >= states.size() - 1)
            return SearchSourceStatus::ready;
        const auto edge = describe({id.value}, w);
        if (edge.transition)
            sink.offer(*edge.transition);
        return edge.status;
    }
    SearchSourceStatus
    incoming(SearchState id, MovementTransitionSink& sink, WorkContext& w) override {
        if (!id.value || id.value >= states.size())
            return SearchSourceStatus::ready;
        const auto edge = describe({id.value - 1}, w);
        if (edge.transition)
            sink.offer(*edge.transition);
        return edge.status;
    }
    SearchPresence presence(SearchState id, WorkContext&) override {
        return {SearchSourceStatus::ready, id.value < states.size()};
    }
};
struct Fixture {
    Memory memory;
    WorkBudget setup{credits}, planning{credits}, physics{credits}, executionWork{credits};
    NavigationSettings options;
    NavigationConfiguration configuration;
    std::shared_ptr<Chain> source;
    std::shared_ptr<SceneWorld> world;
    std::shared_ptr<SteeringRegistry> registry = std::make_shared<SteeringRegistry>();
    std::array<std::shared_ptr<const MovementModel>, 1> allowed{source->model};
    SearchRegistry search;
    IncrementalSearchRegistry incremental;
    SmoothingRegistry smoothing;
    std::unique_ptr<NavigationPlan> plan;
    std::unique_ptr<NavigationSession> session;
    std::optional<MovementExecution> execution;
    ForceHost host;
    WorkContext actual;
    explicit Fixture(bool persistent = false,
                     std::size_t policyBytes = 65536,
                     std::string_view key = steeringAlgorithms::seek,
                     std::optional<PathAvoidanceSettings> avoidance = {},
                     bool ground = false,
                     bool vertical = false,
                     std::size_t goal = 4,
                     ForceCoordination* coordination = nullptr,
                     std::size_t recoveryPhases = 0,
                     bool fluent = false,
                     std::optional<NavigationRecoverySettings> recovery = {},
                     std::shared_ptr<const MovementModel> selected = {},
                     bool allowKicks = false)
        : options([&] {
              auto s = settings(persistent);
              s.following->maximumPolicyBytes = policyBytes;
              s.following->selection.strategy = key;
              s.following->selection.avoidance = avoidance;
              s.following->selection.maximumRecoveryPhases = recoveryPhases;
              s.execution.recovery = recovery;
              return s;
          }()),
          configuration(fluent ? fluentConfig(options, setup, memory)
                               : config(options, setup, memory)),
          source(std::make_shared<Chain>(ground, vertical, std::move(selected))),
          world(std::make_shared<SceneWorld>(BoxBodyWorld{{1},
                                                          {50, 1},
                                                          ground ? Vec3{0, -10, 0} : Vec3{},
                                                          {.1, .1, .1},
                                                          ground || allowKicks,
                                                          0,
                                                          20},
                                             ground ? std::vector<Platform>{{-5, 10, -5, 10}}
                                                    : std::vector<Platform>{})),
          host(*world,
               *world,
               {1},
               source->states[0],
               {2,
                1000,
                20,
                20,
                1e-7,
                1e-7,
                1e-7,
                65536,
                ground ? ForceConstraint::support : ForceConstraint::freeSpace,
                1e-7},
               coordination),
          actual{physics, memory} {
        world->domain = Aabb::fromCorners({-5, -5, -5}, {10, 10, 10});
        NavigationBuilder b;
        b.body({1}, world).configuration(configuration).source(source, {0}, {goal});
        if (persistent) {
            auto made = b.planning(world)
                            .search(incremental)
                            .buildSession(source->states[0],
                                          source->states[goal],
                                          {{22, 1}, {40, 1}, {41, 1}},
                                          planning,
                                          memory);
            require(bool(made.session), "session built");
            session = std::move(made.session);
            for (unsigned i = 0;
                 i < 100 && session->report().phase == NavigationSessionPhase::planning;
                 ++i)
                session->advance(64);
            require(session->report().phase == NavigationSessionPhase::ready,
                    "session proposal ready");
        } else {
            auto made = b.search(search).build(
                source->states[0], source->states[goal], {41, 1}, planning, memory);
            require(bool(made.plan), "plan built");
            plan = std::move(made.plan);
            for (unsigned i = 0; i < 100 && plan->report().phase == NavigationPhase::planning; ++i)
                plan->advance(64);
            require(plan->report().phase == NavigationPhase::ready, "plan proposal ready");
        }
    }
    const MovementSequence* prepared() const {
        return plan ? plan->prepared() : session->prepared();
    }
    NavigationFollowingInput input() {
        return {registry,
                {{70, 1}, prepared() ? prepared()->revision() : SourceRevision{}, allowed, {}},
                {71, 1}};
    }
    NavigationAdmission follow(WorkBudget& work) {
        return plan ? plan->follow(execution, {72, 1}, input(), work)
                    : session->follow({72, 1}, input(), work);
    }
    void cancel() {
        if (plan)
            plan->cancel();
        else
            session->cancel();
    }
    ExecutionReport report() const {
        return plan ? execution->report() : *session->execution();
    }
    ExecutionProposal propose(const AvoidancePhaseInput* avoidance = nullptr) {
        return plan ? execution->propose(host.observe({1}, actual), .125, avoidance)
                    : *session->propose(host.observe({1}, actual), .125, avoidance);
    }
    void acknowledge(const ExecutionReceipt& r) {
        if (plan)
            execution->acknowledge(r);
        else
            session->acknowledge(r);
    }
    void finish() {
        for (unsigned i = 0; i < 2000 && report().phase != ExecutionPhase::completed; ++i) {
            auto p = propose();
            require(bool(p.command), "followed command");
            auto r = host.submit(*p.command, actual);
            require(r.status == ExecutionReceiptStatus::applied,
                    "host physically applies followed movement");
            acknowledge(r);
        }
        require(report().phase == ExecutionPhase::completed && !host.snapshot().owner
                    && (host.snapshot().state.position - source->states.back().position).length()
                           < 1e-6
                    && host.snapshot().state.velocity.length() < 1e-6,
                "full observed arrival under original authority");
    }
};
void configuration() {
    Memory memory;
    WorkBudget work(credits);
    auto common = settings();
    std::vector<double> selected{.75, 0};
    NavigationOverrides profile, request;
    profile.following = *common.following;
    profile.following->weights = selected;
    profile.following->selection.lookAheadDistance = 0;
    request.steering = *common.steering;
    request.steering->maximumSpeed = 0;
    NavigationOverridePolicy permit{};
    permit.steering = permit.following = true;
    auto builder = NavigationConfigurationBuilder()
                       .common(common, {1, 1})
                       .profile(profile, {2, 1})
                       .request(request, {3, 1})
                       .requestPolicy(permit);
    auto r = builder.resolve({4, 1}, limits, work, memory);
    require(r.configuration && r.configuration->origins().following == ConfigurationOrigin::profile
                && r.configuration->origins().steering == ConfigurationOrigin::request
                && r.configuration->values().following->selection.lookAheadDistance == 0,
            "typed layers and zero/provenance preserved");
    selected[0] = .25;
    require(r.configuration->values().following->weights[0] == .75,
            "published weights owned, not host span");
    auto copy = *r.configuration;
    require(copy.values().following->weights.data()
                == r.configuration->values().following->weights.data(),
            "config copies share immutable weights");
    require(builder.resolve({5, 1}, 128).status == ConfigurationStatus::resourcesRequired,
            "legacy resolve cannot bypass following quotas");
    require(builder.requestPolicy({}).resolve({6, 1}, limits, work, memory).status
                == ConfigurationStatus::forbiddenOverride,
            "even equal request requires explicit permission");
    common.following->selection.maximumPhaseCost = -1;
    require(builder.requestPolicy(permit).resolve({7, 1}, limits, work, memory).status
                == ConfigurationStatus::invalidSettings,
            "masked invalid common layer remains invalid");
    common = settings();
    auto base = config(common, work, memory);
    auto sharedLimits = limits;
    sharedLimits.maximumFollowingBytes = 0;
    auto shared =
        NavigationConfigurationBuilder().base(base).resolve({8, 1}, sharedLimits, work, memory);
    require(
        shared.configuration && shared.configuration->followingStatistics().sharedTable
            && shared.configuration->values().following->weights.data()
                   == base.values().following->weights.data(),
        "unchanged base shares its block under zero new table quota; metadata uses the upstream");
    auto restricted = NavigationConfigurationBuilder().base(base).requestPolicy({}).resolve(
        {9, 1}, limits, work, memory);
    require(restricted.configuration
                && NavigationConfigurationBuilder()
                           .base(*restricted.configuration)
                           .requestPolicy(permit)
                           .resolve({10, 1}, limits, work, memory)
                           .status
                       == ConfigurationStatus::forbiddenOverride,
            "base permissions cannot escalate");
    auto shortLimits = limits;
    shortLimits.maximumFollowingCandidates = 1;
    require(NavigationConfigurationBuilder()
                    .common(common, {1, 1})
                    .requestPolicy({})
                    .resolve({11, 1}, shortLimits, work, memory)
                    .status
                == ConfigurationStatus::collectionLimit,
            "global collection cap independent from supplied selection cap");
    common.steering.reset();
    require(NavigationConfigurationBuilder()
                    .common(common, {1, 1})
                    .requestPolicy({})
                    .resolve({12, 1}, limits, work, memory)
                    .status
                == ConfigurationStatus::invalidSettings,
            "following requires one common steering source");
}
struct Metrics {
    std::uint64_t work{}, steps{};
    std::size_t peak{}, journeys{}, curved{}, smoothed{};
};
Metrics native() {
    Metrics total;
    for (bool persistent : {false, true})
        for (bool flight : {false, true})
            for (bool blocked : {false, true}) {
                Memory memory;
                WorkBudget setup(credits), planning(credits), smooth(credits), prepare(credits),
                    execute(credits), physics(credits);
                auto world = std::make_shared<SceneWorld>(
                    BoxBodyWorld{{1}, {50, 1}, {0, -10, 0}, {.1, .1, .1}, true, 0, 20},
                    flight ? std::vector<Platform>{} : std::vector<Platform>{{0, 8, 0, 8}});
                world->domain = Aabb::fromCorners({0, -1, 0}, {8, 8, 8});
                const auto obstacle = rgn_tests::box({3, -.5, 0}, {5, 5, 4});
                if (blocked)
                    world->physics.obstacles.push_back(obstacle);
                const MovementState initial{{1, flight ? 2. : 0., 1},
                                            {},
                                            flight ? std::nullopt
                                                   : std::optional{MovementSupport{1}},
                                            0},
                    terminal{{7, flight ? 2. : 0., 1}, {}, initial.support, 0};
                auto model = MovementBuilder(flight ? demo::flying({8, 40, 100, 40}, {1, 1, 0}, 100)
                                                    : demo::walking({8, 40, 100, 40}, {1, 1, 0}))
                                 .build({51, 1})
                                 .model;
                const std::array<double, 1> durations{2};
                const std::array<MovementChoice, 1> choices{
                    {{model, flight ? 5. : 2.5, durations}}};
                const std::array<std::shared_ptr<const MovementModel>, 1> allowed{model};
                const std::array<VolumeMovementVariant, 1> variants{{{{}, 0}}};
                auto options = settings(persistent);
                options.steering->maximumSpeed = 1;
                NavigationOverrides profile, request;
                profile.following = *options.following;
                profile.following->selection.lookAheadDistance = 1.5;
                request.steering = *options.steering;
                request.steering->maximumSpeed = .5;
                NavigationOverridePolicy permit{};
                permit.steering = true;
                const std::array<MovementCatalogueInput, 1> entries{
                    {{"host.traversal",
                      model->revision(),
                      model,
                      {choices[0].maximumDistance, durations}}}};
                auto catalogue = MovementCatalogueBuilder().entries(entries).build(
                    {63, 1}, limits.movements, setup, memory);
                require(bool(catalogue.catalogue), "common host movement catalogue");
                const std::array<std::string_view, 1> selected{"host.traversal"};
                auto resolved = NavigationConfigurationBuilder()
                                    .common(options, {60, 1})
                                    .profile(profile, {60, 2})
                                    .request(request, {60, 3})
                                    .requestPolicy(permit)
                                    .movements(*catalogue.catalogue, selected, {64, 1})
                                    .movementRequestPolicy({})
                                    .resolve({61, 1}, limits, setup, memory);
                require(resolved.configuration
                            && resolved.configuration->origins().following
                                   == ConfigurationOrigin::profile
                            && resolved.configuration->origins().steering
                                   == ConfigurationOrigin::request
                            && resolved.configuration->movements().size() == 1,
                        "effective layers plus explicit movement selection");
                auto configured = std::move(*resolved.configuration);
                SearchRegistry search;
                IncrementalSearchRegistry incremental;
                SmoothingRegistry smoothing;
                NavigationBuilder root;
                root.body({1}, world).configuration(configured);
                if (flight) {
                    rgn_tests::BoxVolumeGeometry geometry;
                    if (blocked)
                        geometry.solids.push_back(obstacle);
                    auto made = SparseVolumeBuilder().build(
                        geometry,
                        {rgn_tests::box({0, 0, 0}, {8, 8, 8}), {}, {52, 1}},
                        VolumeSettings(2),
                        {1 << 20, 1 << 22, 1024},
                        setup,
                        memory);
                    require(bool(made.volume), "native sparse Volume");
                    std::shared_ptr<const Volume> volume(std::move(made.volume));
                    root.volume(volume, variants, {1 << 20, 1 << 20, 1024});
                } else {
                    const auto floorHeight = world->plane() - world->physics.shape.bottomOffset();
                    const std::array<Triangle, 2> floor{
                        {{{0, floorHeight, 0}, {0, floorHeight, 8}, {8, floorHeight, 8}},
                         {{0, floorHeight, 0}, {8, floorHeight, 8}, {8, floorHeight, 0}}}};
                    auto made = RecastGroundBuilder().build(
                        {floor,
                         {{}, GroundUpAxis::positiveY},
                         rgn_tests::box({-1, -1, -1}, {9, 3, 9}),
                         {53, 1}},
                        {.5, .25, 1, .2, .5, 45, 1.3F, 12, 0, 0, 6, .0001},
                        {1 << 22, 1 << 20, 1024},
                        setup,
                        memory);
                    require(bool(made.mesh), "native Recast Ground");
                    std::shared_ptr<const GroundMesh> mesh(std::move(made.mesh));
                    root.ground(mesh, world, {1, 1}, {512, 1 << 20});
                }
                std::unique_ptr<NavigationPlan> plan;
                std::unique_ptr<NavigationSession> session;
                std::optional<MovementExecution> owner;
                if (persistent) {
                    auto made =
                        root.planning(world)
                            .search(incremental)
                            .buildSession(
                                initial, terminal, {{54, 1}, {55, 1}, {56, 1}}, planning, memory);
                    require(bool(made.session), "native incremental composition");
                    session = std::move(made.session);
                    for (unsigned i = 0;
                         i < 10000 && session->report().phase == NavigationSessionPhase::planning;
                         ++i)
                        session->advance(64);
                    require(session->report().phase == NavigationSessionPhase::ready,
                            "native incremental proposal ready");
                } else {
                    auto made =
                        root.search(search).build(initial, terminal, {56, 1}, planning, memory);
                    require(bool(made.plan), "native static composition");
                    plan = std::move(made.plan);
                    for (unsigned i = 0;
                         i < 10000 && plan->report().phase == NavigationPhase::planning;
                         ++i)
                        plan->advance(64);
                    const auto report = plan->report();
                    if (report.phase != NavigationPhase::ready)
                        std::fprintf(stderr,
                                     "native static flight=%d blocked=%d navigation=%d search=%d "
                                     "source=%d movement=%d\n",
                                     flight,
                                     blocked,
                                     int(report.problem.issue),
                                     int(report.search.status),
                                     int(report.problem.source),
                                     int(report.problem.movement));
                    require(report.phase == NavigationPhase::ready, "native static proposal ready");
                }
                const auto* guide = plan ? plan->prepared() : session->prepared();
                require(guide && guide->phases().size() > 1, "native multi-phase guide");
                // Keep a POSITION waypoint to exercise the subsequent velocity service.
                // This host separately permits its velocity change at followed admission.
                const std::array<std::size_t, 1> keep{1};
                const SmoothingPermissions permission{{57, 1}, allowed, keep, guide->revision()};
                const auto transformed =
                    plan ? plan->smooth(smoothing, permission, {58, 1}, smooth)
                         : session->smooth(smoothing, permission, {58, 1}, smooth);
                require(transformed.committed && transformed.problem.issue == NavigationIssue::none,
                        "native owner publishes smoothing");
                total.smoothed += transformed.report.changed;
                guide = plan ? plan->prepared() : session->prepared();
                require(guide && guide->phases().size() > 1,
                        "followed guide retains position waypoint");
                auto registry = std::make_shared<SteeringRegistry>();
                NavigationFollowingInput input{
                    registry, {{59, 1}, guide->revision(), allowed, {}}, {60, 1}};
                const auto admitted = plan ? plan->follow(owner, {62, 1}, input, prepare)
                                           : session->follow({62, 1}, input, execute);
                require(admitted.status == NavigationAdmissionStatus::ready && admitted.committed
                            && admitted.following->input == SourceRevision{58, 1},
                        "configured following admitted through native owner");
                ForceHost host(*world,
                               *world,
                               {1},
                               initial,
                               {2,
                                1000,
                                20,
                                20,
                                1e-7,
                                1e-7,
                                1e-7,
                                1 << 18,
                                flight ? ForceConstraint::freeSpace : ForceConstraint::support,
                                1e-7});
                WorkContext actual{physics, memory};
                bool curved = false;
                const auto report = [&] { return plan ? owner->report() : *session->execution(); };
                for (unsigned i = 0; i < 10000 && report().phase != ExecutionPhase::completed;
                     ++i) {
                    auto p = plan ? owner->propose(host.observe({1}, actual), .125)
                                  : *session->propose(host.observe({1}, actual), .125);
                    require(bool(p.command), "native followed command");
                    const auto speed = p.command->candidate().request().terminal.velocity.length();
                    require(speed <= .5 + 1e-12,
                            "REQUEST steering cap consumed instead of common speed");
                    curved |= speed > 0;
                    const auto receipt = host.submit(*p.command, actual);
                    require(receipt.status == ExecutionReceiptStatus::applied,
                            "native body force integration");
                    if (plan)
                        owner->acknowledge(receipt);
                    else
                        session->acknowledge(receipt);
                }
                require(report().phase == ExecutionPhase::completed && !host.snapshot().owner
                            && (host.snapshot().state.position - terminal.position).length() < 1e-6
                            && host.snapshot().state.velocity.length() < 1e-6,
                        "observed native full arrival");
                ++total.journeys;
                total.curved += curved;
                total.work += setup.used() + planning.used() + smooth.used() + prepare.used()
                              + execute.used();
                total.steps += host.physicsSteps;
                total.peak = std::max(total.peak, memory.tracked.peak);
            }
    require(total.curved > 0 && total.smoothed > 0,
            "real native smoothing and velocity realization both exercised");
    return total;
}
void composition() {
    static_cast<void>(native());
    for (bool persistent : {false, true}) {
        Fixture f(persistent);
        const auto original = f.prepared()->revision();
        const std::array<std::size_t, 1> fixed{1};
        WorkBudget smooth(credits), prepare(credits);
        const auto changed =
            f.plan ? f.plan->smooth(
                         f.smoothing, {{73, 1}, f.allowed, fixed, original}, {74, 1}, smooth)
                   : f.session->smooth(
                         f.smoothing, {{73, 1}, f.allowed, fixed, original}, {74, 1}, smooth);
        require(changed.committed && changed.report.changed && f.prepared()->phases().size() == 2,
                "owner actually smooths before following");
        const auto planning = f.planning.used();
        const auto admitted = f.follow(persistent ? f.executionWork : prepare);
        require(admitted.status == NavigationAdmissionStatus::ready && admitted.committed
                    && admitted.following && admitted.following->input == SourceRevision{74, 1}
                    && admitted.following->configuration == SourceRevision{61, 1} && !f.prepared()
                    && !f.host.snapshot().owner,
                "bind LAST proposal without actuation");
        auto first = f.propose();
        require(first.command
                    && first.command->candidate().request().terminal.velocity.length() > 0,
                "resolved steering settings consumed through owner");
        f.acknowledge(f.host.submit(*first.command, f.actual));
        f.finish();
        require(f.report().policy && f.report().policy->revision == SourceRevision{71, 1},
                "sole authority retains policy provenance");
        if (persistent)
            require(f.planning.used() == planning && f.executionWork.used() > 0,
                    "session execution grant distinct from planning");
        else
            require(prepare.used() == admitted.following->statistics.work
                        && f.planning.used() > planning,
                    "static preparation grant does not replace original execution grant");
    }
}
void recoveryOnSmoothedGuide(bool fluent = false) {
    for (const auto persistent : {false, true}) {
        Fixture f(persistent,
                  65536,
                  steeringAlgorithms::seek,
                  {},
                  !persistent,
                  false,
                  4,
                  nullptr,
                  1,
                  fluent);
        const auto original = f.prepared()->revision();
        const std::array<std::size_t, 1> retained{1};
        WorkBudget smooth(credits), prepare(credits);
        const auto changed =
            f.plan ? f.plan->smooth(
                         f.smoothing, {{73, 1}, f.allowed, retained, original}, {74, 1}, smooth)
                   : f.session->smooth(
                         f.smoothing, {{73, 1}, f.allowed, retained, original}, {74, 1}, smooth);
        require(changed.committed && changed.report.changed && f.prepared()->phases().size() == 2,
                "actual smoothing with a preserved first boundary");
        const auto& suffix = f.prepared()->phases().back().candidate.request();
        const auto destination = suffix.terminal;
        const auto duration = suffix.duration;
        require(f.follow(persistent ? f.executionWork : prepare).committed,
                "resolved recovery setting reaches the native plan or session");
        for (unsigned i = 0; i < 100; ++i) {
            const auto command = f.propose();
            require(bool(command.command), "approach the smoothed boundary");
            const auto receipt = f.host.submit(*command.command, f.actual);
            require(receipt.status == ExecutionReceiptStatus::applied, "observe smoothed movement");
            f.acknowledge(receipt);
            if (command.command->phaseFinal())
                break;
        }
        f.host.impulse({0, 0, .25});
        const auto used = f.report().work;
        const auto resident = f.memory.tracked.live;
        const auto proposal = f.propose();
        require(proposal.command && proposal.command->kind() == MovementCommandKind::transition
                    && proposal.command->candidate().request().terminal == destination
                    && proposal.command->candidate().request().duration == duration
                    && proposal.update.report.recoveryNeeded && f.memory.tracked.live == resident,
                "recovery uses the smoothed suffix without retaining additional PMR storage");
        const auto bridgeWork = f.report().work - used;
        f.acknowledge(f.host.submit(*proposal.command, f.actual));
        f.finish();
        std::printf(
            "smoothed %s recovery bridge_work=%llu resident_bytes=%zu peak_prepare_bytes=%zu\n",
            persistent ? "volume session" : "ground plan",
            static_cast<unsigned long long>(bridgeWork),
            resident,
            f.report().peakPreparationBytes);
    }
}

NavigationRecoverySettings recoverySettings(double velocity = .25) {
    return {RecoveryDeviationLimits{.25, velocity},
            RecoveryContinuation::replan,
            RecoveryContinuation::waitForObservation};
}
void recoveryPolicyConfiguration() {
    Memory memory;
    WorkBudget work(credits);
    auto common = settings();
    common.following->selection.adaptive = AdaptiveFollowingSettings{.25, .5, 2};
    common.execution.recovery = recoverySettings();
    auto captured = fluentConfig(common, work, memory);
    require(captured.origins().execution == ConfigurationOrigin::profile
                && captured.values().execution.recovery->rejoin->maximumVelocityError == .25,
            "native execution/recovery chain publishes the whole typed profile section");
    require(captured.origins().following == ConfigurationOrigin::profile
                && captured.values().following->selection.adaptive->lookAheadTime == .5,
            "the native following chain publishes adaptive opt-in with the following section");
    common.execution.recovery->rejoin->maximumVelocityError = 9;
    require(captured.values().execution.recovery->rejoin->maximumVelocityError == .25,
            "policy values never borrow their original source");
    NavigationOverrides request;
    request.execution = captured.values().execution;
    request.execution->recovery->rejoin.reset();
    auto builder = NavigationConfigurationBuilder().base(captured).request(request, {62, 1});
    require(builder.resolve({64, 1}, limits, work, memory).status
                == ConfigurationStatus::forbiddenOverride,
            "the existing whole execution permission also protects recovery");
    NavigationOverridePolicy permission{};
    permission.execution = true;
    // A base keeps its request permissions; publish the permitted base first.
    auto permitted = NavigationConfigurationBuilder()
                         .common(common, {60, 1})
                         .requestPolicy(permission)
                         .resolve({61, 1}, limits, work, memory);
    require(bool(permitted.configuration), "permitted common recovery section");
    auto replaced = NavigationConfigurationBuilder()
                        .base(*permitted.configuration)
                        .request(request, {62, 1})
                        .resolve({64, 1}, limits, work, memory);
    require(replaced.configuration && !replaced.configuration->values().execution.recovery->rejoin
                && replaced.configuration->origins().execution == ConfigurationOrigin::request,
            "explicit missing envelope disables bridges without an implicit recursive merge");
    for (unsigned invalid = 0; invalid < 4; ++invalid) {
        auto bad = common;
        if (invalid == 0)
            bad.execution.recovery->rejoin->maximumPositionError = -1;
        else if (invalid == 1)
            bad.execution.recovery->rejoin->maximumVelocityError =
                std::numeric_limits<double>::infinity();
        else if (invalid == 2)
            bad.execution.recovery->rejoin->maximumPositionError =
                std::numeric_limits<double>::quiet_NaN();
        else
            bad.execution.recovery->afterDeviation = static_cast<RecoveryContinuation>(999);
        require(NavigationConfigurationBuilder()
                        .common(bad, {60, 1})
                        .requestPolicy({})
                        .resolve({61, 1}, limits, work, memory)
                        .status
                    == ConfigurationStatus::invalidSettings,
                "invalid behavioral envelopes and continuation values never publish");
    }
    common.execution.recovery->rejoin = RecoveryDeviationLimits{0, 0};
    require(bool(NavigationConfigurationBuilder()
                     .common(common, {60, 1})
                     .requestPolicy({})
                     .resolve({61, 1}, limits, work, memory)
                     .configuration),
            "zero errors are exact public values, not invalid or unlimited");
}
void recoveryBoundary(Fixture& f) {
    WorkBudget preparation(credits);
    require(f.follow(f.session ? f.executionWork : preparation).committed,
            "native policy and following share the sole admitted owner");
    for (unsigned tick = 0; tick < 100; ++tick) {
        const auto proposal = f.propose();
        require(bool(proposal.command), "approach an observed recoverable boundary");
        const auto receipt = f.host.submit(*proposal.command, f.actual);
        require(receipt.status == ExecutionReceiptStatus::applied, "actual boundary effects");
        f.acknowledge(receipt);
        if (proposal.command->phaseFinal())
            return;
    }
    require(false, "the bounded prefix must reach a phase boundary");
}
void recoveryPolicyJunctions() {
    for (const bool ground : {false, true})
        for (const double impulse : {.25, .250001}) {
            Fixture f(false,
                      65536,
                      steeringAlgorithms::seek,
                      {},
                      ground,
                      false,
                      4,
                      nullptr,
                      1,
                      true,
                      recoverySettings());
            recoveryBoundary(f);
            f.host.impulse({0, 0, impulse});
            const auto resident = f.memory.tracked.live;
            const auto allocations = f.memory.tracked.allocations;
            const auto proposal = f.propose();
            const auto& report = proposal.update.report;
            require(report.recovery && !report.recovery->stopObserved
                        && f.memory.tracked.live == resident,
                    "fixed policy decision adds no retained PMR storage");
            if (impulse == .25) {
                require(proposal.command
                            && proposal.command->kind() == MovementCommandKind::transition
                            && report.recovery->action == RecoveryAction::rejoinPath,
                        "inclusive velocity envelope permits the physically prepared bridge");
                f.acknowledge(f.host.submit(*proposal.command, f.actual));
                require(!f.report().recovery, "applied bridge clears its provisional intention");
                f.finish();
            } else
                require(!proposal.command && report.phase == ExecutionPhase::needsInterruption
                            && report.recovery->action == RecoveryAction::stopThenReplan
                            && f.host.snapshot().owner
                            && f.memory.tracked.allocations == allocations,
                        "a larger deviation never attempts a bridge or releases its owner");
        }
    for (const double error : {.25, .250001}) {
        Fixture measured(false,
                         65536,
                         steeringAlgorithms::seek,
                         {},
                         false,
                         false,
                         4,
                         nullptr,
                         1,
                         true,
                         recoverySettings());
        recoveryBoundary(measured);
        auto observation = measured.host.observe({1}, measured.actual);
        ++observation.version;
        observation.state.position.z += error;
        const auto proposal = measured.execution->propose(observation, .125);
        require(proposal.update.report.recovery && bool(proposal.command) == (error == .25)
                    && proposal.update.report.recovery->action
                           == (error == .25 ? RecoveryAction::rejoinPath
                                            : RecoveryAction::stopThenReplan),
                "position measurements have their own inclusive envelope independent of velocity");
        // Synthetic measurement: test preparation/selection only, never submit
        // a command pretending the physical host has moved to this position.
    }
    auto disabled = recoverySettings();
    disabled.rejoin.reset();
    Fixture f(
        false, 65536, steeringAlgorithms::seek, {}, false, false, 4, nullptr, 1, true, disabled);
    recoveryBoundary(f);
    f.host.impulse({0, 0, .01});
    require(!f.propose().command && f.report().recovery->action == RecoveryAction::stopThenReplan,
            "an explicit absent envelope disables a bridge despite its legacy phase cap");
}
void recoveryPolicyRefusals() {
    for (const bool ground : {false, true}) {
        Fixture f(false,
                  65536,
                  steeringAlgorithms::seek,
                  {},
                  ground,
                  false,
                  4,
                  nullptr,
                  1,
                  true,
                  recoverySettings(100));
        recoveryBoundary(f);
        f.host.impulse({0, 0, 50});
        const auto refused = f.propose();
        require(!refused.command && refused.update.report.recovery
                    && refused.update.report.recovery->action == RecoveryAction::stopThenReplan
                    && refused.update.report.problem.issue == ExecutionIssue::movementFailure
                    && refused.update.report.problem.movement != MovementStatus::ready,
                "a generous behavioral envelope never relaxes the model's speed/physics");
        Fixture stale(false,
                      65536,
                      steeringAlgorithms::seek,
                      {},
                      ground,
                      false,
                      4,
                      nullptr,
                      1,
                      true,
                      recoverySettings());
        recoveryBoundary(stale);
        ++stale.world->physics.version.revision;
        const auto expired = stale.propose();
        require(!expired.command && expired.update.report.recovery
                    && expired.update.report.recovery->action == RecoveryAction::waitForObservation
                    && !expired.update.report.recovery->stopObserved
                    && expired.update.report.problem.movement == MovementStatus::stale
                    && expired.update.report.interruptionRequested,
                "stale geometry selects waiting only behind the physical stop barrier");
        Fixture middle(false,
                       65536,
                       steeringAlgorithms::seek,
                       {},
                       ground,
                       false,
                       4,
                       nullptr,
                       1,
                       true,
                       recoverySettings());
        WorkBudget work(credits);
        require(middle.follow(work).committed, "mid-phase authority");
        auto begin = middle.propose();
        middle.acknowledge(middle.host.submit(*begin.command, middle.actual));
        middle.host.impulse({0, 0, .01});
        const auto unsupported = middle.propose();
        require(!unsupported.command
                    && unsupported.update.report.recovery->action == RecoveryAction::stopThenReplan,
                "a small mid-phase deviation does not invent a junction capability");
    }
}
void recoveryPolicyResources() {
    Memory memory;
    WorkBudget capture(credits);
    auto common = settings();
    auto input = NavigationConfigurationBuilder()
                     .common(common, {60, 1})
                     .requestPolicy({})
                     .capture({8192, 16, 32, 32, 64, 1 << 20}, capture, memory);
    require(bool(input.input), "owned common input for exact setup budgets");
    struct Measurement {
        ConfigurationStatus status;
        NavigationCompositionStatistics composition;
        std::uint64_t resolution;
    };
    const auto attempt =
        [&](std::uint64_t setupCredits, std::size_t bytes, std::uint64_t resolutionCredits) {
            WorkBudget setup(setupCredits), resolution(resolutionCredits);
            NavigationProfileBuilder builder(
                *input.input, {63, 1}, {61, 1}, {4096, 0, bytes}, setup, memory);
            builder.execution(common.execution).recovery(recoverySettings()).end();
            const auto result = builder.build(limits, resolution, memory);
            return Measurement{result.status, builder.compositionStatistics(), resolution.used()};
        };
    const auto probe = attempt(credits, 65536, credits);
    require(probe.status == ConfigurationStatus::ready && probe.composition.work > 0
                && probe.composition.peakBytes > 0 && probe.resolution > 0,
            "measure explicit setup/table work and retained setup allocation");
    require(attempt(probe.composition.work, probe.composition.peakBytes, probe.resolution).status
                == ConfigurationStatus::ready,
            "the measured exact setup, byte and resolution grants suffice");
    require(
        attempt(probe.composition.work - 1, probe.composition.peakBytes, probe.resolution).status
                == ConfigurationStatus::workLimit
            && attempt(probe.composition.work, probe.composition.peakBytes - 1, probe.resolution)
                       .status
                   == ConfigurationStatus::memoryLimit
            && attempt(probe.composition.work, probe.composition.peakBytes, probe.resolution - 1)
                       .status
                   == ConfigurationStatus::workLimit,
        "one missing setup credit, byte or resolution credit refuses without implicit growth");
    std::printf("recovery setup_work=%llu setup_peak_bytes=%zu resolution_work=%llu\n",
                static_cast<unsigned long long>(probe.composition.work),
                probe.composition.peakBytes,
                static_cast<unsigned long long>(probe.resolution));
    for (const bool enough : {true, false}) {
        Fixture f(true,
                  65536,
                  steeringAlgorithms::seek,
                  {},
                  false,
                  false,
                  4,
                  nullptr,
                  1,
                  true,
                  recoverySettings());
        recoveryBoundary(f);
        f.host.impulse({0, 0, .125});
        if (!enough)
            require(f.executionWork.consume(f.executionWork.limit() - f.executionWork.used() - 1),
                    "leave only the explicit observation credit");
        const auto work = f.report().work;
        const auto retained = f.memory.tracked.live;
        const auto proposal = f.propose();
        require(f.memory.tracked.live == retained, "decision and bridge retain no new table");
        if (enough)
            require(proposal.command && f.report().work > work,
                    "bridge preparation consumes its original execution grant");
        else
            require(!proposal.command && f.executionWork.exhausted()
                        && f.report().problem.movement == MovementStatus::workLimit
                        && f.report().recovery->action == RecoveryAction::stopThenReplan,
                    "an exhausted bridge never retries or renews the execution grant");
    }
}
void recoveryPolicyAuthority() {
    for (const bool ground : {false, true})
        for (const bool staleInput : {false, true}) {
            Fixture f(true,
                      65536,
                      steeringAlgorithms::seek,
                      {},
                      ground,
                      false,
                      4,
                      nullptr,
                      1,
                      true,
                      recoverySettings());
            WorkBudget repair(credits), replacement(credits);
            require(f.follow(f.executionWork).committed, "owned session recovery policy");
            const auto begin = f.propose();
            f.acknowledge(f.host.submit(*begin.command, f.actual));
            // Both policies use the existing fixed-start LPA* after stop. A real
            // impulse needs a physically prepared connector back to canonical 0.
            if (!staleInput)
                f.host.impulse({0, 0, .01});
            auto observed = f.host.observe({1}, f.actual);
            if (staleInput)
                --observed.version;
            const auto refused = f.session->propose(observed, .125);
            require(refused && !refused->command && refused->update.report.recovery
                        && refused->update.report.recovery->action
                               == (staleInput ? RecoveryAction::waitForObservation
                                              : RecoveryAction::stopThenReplan)
                        && !refused->update.report.recovery->stopObserved,
                    "waiting is an intent, not release of the moving authority");
            const auto stop = f.propose();
            require(stop.command && stop.command->kind() == MovementCommandKind::interrupt,
                    "the same owner issues its existing physical interruption");
            const auto unknown = f.host.submit(*stop.command, f.actual);
            require(unknown.status == ExecutionReceiptStatus::unknown, "asynchronous stop receipt");
            f.acknowledge(unknown);
            require(!f.report().recovery->stopObserved
                        && f.report().authority == ExecutionAuthority::unknown,
                    "unknown stop effects never become an observed stop");
            for (unsigned tick = 0; tick < 100 && f.host.stopping(); ++tick)
                f.host.safetyTick(.125, f.actual);
            auto stopped = f.host.snapshot();
            require(!stopped.owner && stopped.state.velocity == Vec3{}, "real host stopped");
            require(!f.session->reanchorFromStop({stopped, {0}, {}}, {41, 2}, repair).accepted()
                        && repair.used() == 0 && !f.report().recovery->stopObserved,
                    "a free observation cannot replace reconciliation of the pending stop");
            f.acknowledge(
                f.host.reconcile(stop.command->execution(), stop.command->sequence(), f.actual));
            require(f.report().recovery->stopObserved
                        && f.report().phase == ExecutionPhase::interrupted,
                    "only the applied stop receipt unlocks continuation");
            const auto connector =
                staleInput ? std::optional<SearchAction>{} : std::optional{SearchAction{0}};
            require(
                f.session->reanchorFromStop({stopped, {0}, connector}, {41, 2}, repair).accepted(),
                "fresh canonical input and explicit grant refresh the existing planner");
            for (unsigned tick = 0;
                 tick < 100 && f.session->report().phase == NavigationSessionPhase::planning;
                 ++tick)
                f.session->advance(64);
            require(f.session->report().phase == NavigationSessionPhase::ready
                        && f.session->follow({72, 2}, f.input(), replacement).committed
                        && !f.report().recovery,
                    "new admission has a distinct identity/grant and no stale recovery intent");
            f.finish();
        }
}
NavigationRecoverySettings retargetSettings(double velocity = .25) {
    auto selected = recoverySettings(velocity);
    selected.rejoinDuringPhase = true;
    return selected;
}
MovementCommand retargetPrefix(Fixture& f) {
    WorkBudget preparation(credits);
    require(f.follow(f.session ? f.executionWork : preparation).committed, "retarget authority");
    const auto begin = f.propose();
    require(begin.command && begin.command->kind() == MovementCommandKind::begin, "begin guide");
    f.acknowledge(f.host.submit(*begin.command, f.actual));
    const auto step = f.propose();
    require(step.command && step.command->kind() == MovementCommandKind::advance
                && !step.command->phaseFinal(),
            "advance inside a phase");
    f.acknowledge(f.host.submit(*step.command, f.actual));
    require(f.report().phase == ExecutionPhase::active, "confirmed engaged prefix");
    return *step.command;
}
void retargetJourneys() {
    for (const bool persistent : {false, true})
        for (const bool ground : {false, true}) {
            Fixture f(persistent,
                      65536,
                      steeringAlgorithms::seek,
                      {},
                      ground,
                      false,
                      4,
                      nullptr,
                      1,
                      true,
                      retargetSettings());
            const auto duration = f.prepared()->duration();
            const auto old = retargetPrefix(f);
            const auto planning = f.planning.used();
            for (unsigned correction = 0; correction < 2; ++correction) {
                if (correction) {
                    const auto step = f.propose();
                    f.acknowledge(f.host.submit(*step.command, f.actual));
                }
                f.host.impulse({0, 0, .01});
                const auto before = f.host.snapshot();
                const auto elapsed = f.report().elapsed;
                const auto index = f.report().movementIndex;
                const auto resident = f.memory.tracked.live;
                const auto changed = f.propose();
                require(changed.command && changed.command->kind() == MovementCommandKind::retarget
                            && changed.command->before().state == before.state
                            && changed.command->before().time
                                       + changed.command->candidate().request().duration
                                   == old.before().time + old.candidate().request().duration
                            && f.memory.tracked.live == resident,
                        "one suffix attempt preserves the deadline without a retained guide copy");
                const auto applied = f.host.submit(*changed.command, f.actual);
                require(applied.status == ExecutionReceiptStatus::applied
                            && f.host.snapshot().state == before.state
                            && f.host.snapshot().time == before.time
                            && f.host.snapshot().owner == before.owner,
                        "retarget applies without teleport, impulse replay or release");
                f.acknowledge(applied);
                require(f.report().phase == ExecutionPhase::active && f.report().elapsed == elapsed
                            && f.report().movementIndex == index && !f.report().recovery,
                        "receipt replaces only the local suffix and clears provisional intent");
            }
            for (unsigned tick = 0; tick < 200
                                    && !(f.report().movementIndex == f.source->states.size() - 2
                                         && f.report().movementElapsed > 0);
                 ++tick) {
                const auto step = f.propose();
                require(bool(step.command), "reach the final active phase");
                f.acknowledge(f.host.submit(*step.command, f.actual));
            }
            f.host.impulse({0, 0, .01});
            const auto last = f.propose();
            require(last.command && last.command->kind() == MovementCommandKind::retarget
                        && last.command->releasesAtPhaseEnd()
                        && last.command->before().time
                                   + last.command->candidate().request().duration
                               == duration,
                    "final-phase retarget keeps its original release/deadline");
            f.acknowledge(f.host.submit(*last.command, f.actual));
            f.finish();
            require(f.host.snapshot().time == duration
                        && (!persistent || f.planning.used() == planning),
                    "same guide arrival time, with no session planning grant spent by recovery");
        }
}
struct OpaqueModel final : MovementModel {
    SourceRevision current{20, 1};
    std::shared_ptr<const MovementModel> inner;
    bool events{};
    explicit OpaqueModel(bool ground, bool events = false)
        : inner(MovementBuilder(ground ? demo::walking({20, 40, 20, 10}, {1, 1, 0})
                                       : demo::flying({20, 40, 20, 10}, {1, 1, 0}, 100))
                    .build(current)
                    .model),
          events(events) {}
    SourceRevision revision() const noexcept override {
        return current;
    }
    MovementPrediction predict(const MovementRequest& r, Vec3 g, WorkContext& w) const override {
        auto result = inner->predict(r, g, w);
        if (events) {
            result.program.initialVelocityChange = {0, 0, .01};
            result.program.terminalVelocityChange = {0, 0, -.01};
        }
        return result;
    }
    MovementSampleResult
    sample(const MovementCandidate& c, double t, WorkContext& w) const override {
        return inner->sample(c, t, w);
    }
    MovementBoundsResult
    bounds(const MovementCandidate& c, double a, double b, WorkContext& w) const override {
        return inner->bounds(c, a, b, w);
    }
};
void retargetCapabilities() {
    for (const bool ground : {false, true})
        for (const bool events : {false, true}) {
            auto model = std::make_shared<OpaqueModel>(ground, events);
            Fixture f(false,
                      65536,
                      steeringAlgorithms::seek,
                      {},
                      ground,
                      false,
                      4,
                      nullptr,
                      1,
                      true,
                      retargetSettings(),
                      model,
                      events);
            retargetPrefix(f);
            f.host.impulse({0, 0, .01});
            const auto before = f.host.snapshot();
            const auto refused = f.propose();
            require(
                !refused.command && refused.update.report.phase == ExecutionPhase::needsInterruption
                    && refused.update.report.problem.movement == MovementStatus::unsupported
                    && refused.update.report.recovery->action == RecoveryAction::stopThenReplan
                    && f.host.snapshot().state == before.state && f.host.snapshot().owner,
                "opaque semantics and already applied events cannot gain retarget by inference");
        }
    Fixture impossible(false,
                       65536,
                       steeringAlgorithms::seek,
                       {},
                       false,
                       false,
                       4,
                       nullptr,
                       1,
                       true,
                       retargetSettings(100));
    retargetPrefix(impossible);
    impossible.host.impulse({0, 0, 50});
    const auto rejected = impossible.propose();
    require(!rejected.command && rejected.update.report.phase == ExecutionPhase::needsInterruption
                && rejected.update.report.problem.movement != MovementStatus::ready,
            "a loose envelope does not make an impossible physical suffix executable");
}
void settleRetargetStop(Fixture& f, const MovementCommand& stop) {
    const auto unknown = f.host.submit(stop, f.actual);
    f.acknowledge(unknown);
    for (unsigned tick = 0; tick < 100 && f.host.stopping(); ++tick)
        f.host.safetyTick(.125, f.actual);
    f.acknowledge(f.host.reconcile(stop.execution(), stop.sequence(), f.actual));
    require(f.report().phase == ExecutionPhase::interrupted && !f.host.snapshot().owner,
            "the retained physical owner stops through its existing receipt protocol");
}
void retargetReceipts() {
    for (const unsigned mode : {0U, 1U, 2U}) {
        Fixture f(true,
                  65536,
                  steeringAlgorithms::seek,
                  {},
                  false,
                  false,
                  4,
                  nullptr,
                  1,
                  true,
                  retargetSettings());
        const auto old = retargetPrefix(f);
        f.host.impulse({0, 0, .01});
        const auto changed = f.propose();
        require(changed.command && changed.command->kind() == MovementCommandKind::retarget,
                "pending retarget");
        const auto& command = *changed.command;
        if (mode == 0) {
            const auto used = f.report().work;
            f.acknowledge(
                {command.execution(), command.sequence(), ExecutionReceiptStatus::unknown, {}, {}});
            require(!f.propose().command && f.report().authority == ExecutionAuthority::unknown
                        && f.report().work == used && f.report().movementElapsed == old.end(),
                    "unknown retarget retains the prior local clock and never resubmits");
            f.session->requestInterruption();
            f.acknowledge(f.host.submit(command, f.actual));
        } else if (mode == 1) {
            WorkBudget denied(0);
            WorkContext noEffects{denied, f.memory};
            const auto before = f.host.snapshot();
            const auto declined = f.host.submit(command, noEffects);
            require(declined.status == ExecutionReceiptStatus::declined
                        && f.host.snapshot().state == before.state,
                    "target refusal consumes the message without replacement effects");
            f.acknowledge(declined);
        } else {
            auto applied = f.host.submit(command, f.actual);
            require(applied.status == ExecutionReceiptStatus::applied,
                    "actual replacement effects");
            applied.problem = {ExecutionIssue::movementFailure, MovementStatus::stale};
            f.acknowledge(applied);
        }
        const auto stop = f.propose();
        require(stop.command && stop.command->kind() == MovementCommandKind::interrupt
                    && stop.command->candidate().request().duration
                           == (mode == 1 ? old.candidate().request().duration
                                         : command.candidate().request().duration),
                "interruption addresses whichever trajectory the receipt actually applied");
        settleRetargetStop(f, *stop.command);
    }
    Fixture changed(true,
                    65536,
                    steeringAlgorithms::seek,
                    {},
                    false,
                    false,
                    4,
                    nullptr,
                    1,
                    true,
                    retargetSettings());
    retargetPrefix(changed);
    const auto step = changed.propose();
    auto receipt = changed.host.submit(*step.command, changed.actual);
    require(receipt.status == ExecutionReceiptStatus::applied, "actual step before disturbance");
    // This test target includes a real disturbance in its applied transaction
    // and returns the resulting fresh state, not a predicted/fabricated pose.
    changed.host.impulse({0, 0, .01});
    receipt.observation = changed.host.snapshot();
    changed.acknowledge(receipt);
    require(changed.report().phase == ExecutionPhase::active && changed.report().recoveryNeeded,
            "a small deviation reported after applied effects retains the same authority");
    const auto repair = changed.propose();
    require(repair.command && repair.command->kind() == MovementCommandKind::retarget,
            "receipt-backed deviation prepares its suffix on the next explicit call");
    changed.acknowledge(changed.host.submit(*repair.command, changed.actual));
    changed.finish();
}
void retargetResources() {
    std::uint64_t exact{};
    for (unsigned mode = 0; mode < 3; ++mode) {
        Fixture f(true,
                  65536,
                  steeringAlgorithms::seek,
                  {},
                  false,
                  false,
                  4,
                  nullptr,
                  1,
                  true,
                  retargetSettings());
        retargetPrefix(f);
        f.host.impulse({0, 0, .01});
        if (mode)
            require(f.executionWork.consume(f.executionWork.limit() - f.executionWork.used() - exact
                                            + (mode == 2 ? 1 : 0)),
                    "retain exact explicit suffix grant");
        const auto used = f.report().work;
        const auto live = f.memory.tracked.live;
        const auto result = f.propose();
        if (mode == 0) {
            exact = f.report().work - used;
            require(exact > 0 && result.command, "measured retarget work");
            std::printf("retarget suffix_work=%llu retained_delta=%zu\n",
                        static_cast<unsigned long long>(exact),
                        f.memory.tracked.live - live);
        } else if (mode == 1)
            require(result.command && f.report().work - used == exact
                        && !f.executionWork.exhausted(),
                    "the measured exact grant suffices without renewal");
        else
            require(!result.command && f.executionWork.exhausted()
                        && f.report().problem.movement == MovementStatus::workLimit
                        && f.report().phase == ExecutionPhase::needsInterruption,
                    "one missing credit interrupts without retry or implicit growth");
        require(f.memory.tracked.live == live, "no new retained PMR table for a suffix");
    }
}
void retargetEpochs() {
    for (unsigned mode = 0; mode < 3; ++mode) {
        auto model = std::make_shared<OpaqueModel>(false);
        Fixture f(true,
                  65536,
                  steeringAlgorithms::seek,
                  {},
                  false,
                  false,
                  4,
                  nullptr,
                  1,
                  true,
                  retargetSettings(),
                  mode == 1 ? model : std::shared_ptr<const MovementModel>{});
        retargetPrefix(f);
        f.host.impulse({0, 0, .01});
        auto observation = f.host.observe({1}, f.actual);
        if (mode == 0)
            ++f.world->physics.version.revision;
        else if (mode == 1)
            ++model->current.revision;
        else
            observation.version = 0;
        const auto refused = f.session->propose(observation, .125);
        require(refused && !refused->command
                    && refused->update.report.phase == ExecutionPhase::needsInterruption
                    && refused->update.report.recovery->action
                           == RecoveryAction::waitForObservation,
                "stale model/world/observation cannot seed a replacement");
    }
}
void transactions() {
    for (bool persistent : {false, true})
        for (bool unknown : {false, true}) {
            Fixture f(
                persistent, unknown ? 65536 : 0, unknown ? "missing" : steeringAlgorithms::seek);
            WorkBudget work(credits);
            const auto* guide = f.prepared();
            const auto r = f.follow(work);
            require(
                !r.committed && r.status == NavigationAdmissionStatus::refused
                    && f.prepared() == guide && !f.host.snapshot().owner
                    && r.problem.movement
                           == (unknown ? MovementStatus::unsupported : MovementStatus::memoryLimit),
                "missing strategy/zero policy quota refuses without fallback or transfer");
        }
    for (bool persistent : {false, true}) {
        Fixture f(persistent);
        auto old = f.input();
        const auto before = f.prepared();
        old.permissions.input = {0, 0};
        WorkBudget work(credits);
        const auto refused = f.plan ? f.plan->follow(f.execution, {72, 1}, old, work)
                                    : f.session->follow({72, 1}, old, work);
        require(!refused.committed && refused.problem.movement == MovementStatus::stale
                    && f.prepared() == before && !f.host.snapshot().owner,
                "old ordinal binding preserves guide and never falls back");
        require(f.follow(f.executionWork).committed, "explicit corrected admission");
        const auto count = f.memory.tracked.allocations, used = work.used();
        require(f.follow(work).status == NavigationAdmissionStatus::authorityUnresolved
                    && count == f.memory.tracked.allocations && used == work.used(),
                "existing unstarted authority rejects BEFORE preparation/allocation");
        f.finish();
        if (f.plan)
            require(f.follow(work).status == NavigationAdmissionStatus::authorityUnresolved,
                    "terminal static slot is never overwritten");
        else
            require(f.session->follow({72, 1}, f.input(), work).status
                        == NavigationAdmissionStatus::notReady,
                    "consumed proposal cannot be reused");
    }
}
void authority() {
    for (bool persistent : {false, true}) {
        for (unsigned fault = 0; fault < 3; ++fault) {
            Fixture f(persistent);
            WorkBudget work(credits);
            f.memory.armed = true;
            f.memory.allocate = [&] {
                if (fault == 0)
                    f.cancel();
                else if (fault == 1)
                    f.follow(work);
                else
                    f.world->physics.version = {50, 2};
            };
            const auto r = f.follow(work);
            require(!r.committed && r.status == NavigationAdmissionStatus::refused
                        && !f.host.snapshot().owner,
                    "allocation callback cancel/reentry/stale cannot publish authority");
        }
        {
            Fixture f(persistent);
            WorkBudget rejected(credits), reentry(credits);
            auto registry = std::make_shared<SteeringRegistry>();
            auto token = std::make_shared<RetireAction>();
            token->action = [&] { static_cast<void>(f.follow(reentry)); };
            registry->add("host.retirement", [token](const auto&, const auto&, auto&) {
                return SteeringVelocity{SteeringStatus::ready, Vec3{}};
            });
            token.reset();
            auto input = f.input();
            input.registry = std::move(registry);
            input.permissions.input = {0, 0};
            const auto r = f.plan ? f.plan->follow(f.execution, {72, 1}, std::move(input), rejected)
                                  : f.session->follow({72, 1}, std::move(input), rejected);
            require(
                !r.committed && (f.plan ? !f.execution : !f.session->execution())
                    && (f.plan ? f.plan->report().phase == NavigationPhase::failed
                               : f.session->report().phase == NavigationSessionPhase::failed),
                "last rejected registry owner retires inside guards, never reenters a fresh admission after guard exit");
        }
        Fixture f(persistent);
        require(f.follow(f.executionWork).committed, "follow admission");
        auto p = f.propose();
        require(bool(p.command), "begin proposal");
        auto receipt = f.host.submit(*p.command, f.actual);
        f.acknowledge(
            {receipt.execution, receipt.sequence, ExecutionReceiptStatus::unknown, {}, {}});
        const auto used = f.executionWork.used(), planning = f.planning.used();
        require(!f.propose().command && f.executionWork.used() == used
                    && f.planning.used() == planning,
                "unknown receipt blocks all policy work");
        f.acknowledge(receipt);
        f.finish();
    }
    {
        WorkBudget episode(credits), nextExecution(credits);
        Fixture f(true);
        require(f.follow(f.executionWork).committed, "old followed authority");
        f.finish();
        auto changes = SearchChangeSetBuilder().states({}).build(
            {40, 1}, {40, 2}, {16, 65536}, episode, f.memory);
        require(bool(changes.changes), "explicit unchanged graph episode");
        require(f.session->update(f.world, *changes.changes, {41, 2}, episode).committed,
                "new planning proposal under terminal old execution");
        for (unsigned i = 0;
             i < 100 && f.session->report().phase == NavigationSessionPhase::planning;
             ++i)
            f.session->advance(64);
        require(f.prepared(), "new guide ready");
        const auto allocations = f.memory.tracked.allocations;
        require(!f.session->follow({72, 1}, f.input(), nextExecution).committed
                    && nextExecution.used() == 0 && f.memory.tracked.allocations == allocations,
                "execution identity cannot be reused before any allocation");
        f.memory.armed = true;
        f.memory.retire = [&] { f.cancel(); };
        const auto r = f.session->follow({72, 2}, f.input(), nextExecution);
        require(!r.committed && r.status == NavigationAdmissionStatus::refused
                    && f.session->report().phase == NavigationSessionPhase::cancelled
                    && !f.host.snapshot().owner,
                "terminal old policy retirement cancels BEFORE publishing its replacement");
    }
    {
        Fixture f;
        const auto* guide = f.prepared();
        static_cast<void>(f.planning.consume(f.planning.limit() - f.planning.used()));
        static_cast<void>(f.planning.consume(1));
        WorkBudget fresh(credits);
        const auto allocations = f.memory.tracked.allocations;
        auto r = f.follow(fresh);
        require(
            !r.committed && r.status == NavigationAdmissionStatus::refused && fresh.used() == 0
                && f.prepared() == guide && f.memory.tracked.allocations == allocations,
            "fresh preparation grant cannot revive the static owner's exhausted execution grant");
    }
}
void resources() {
    Memory memory;
    auto common = settings();
    WorkBudget baseline(credits);
    const auto beforeAllocations = memory.tracked.allocations;
    auto first = NavigationConfigurationBuilder()
                     .common(common, {1, 1})
                     .requestPolicy({})
                     .resolve({2, 1}, limits, baseline, memory);
    require(bool(first.configuration), "resolution baseline");
    const auto needed = baseline.used(),
               allocations = memory.tracked.allocations - beforeAllocations;
    first.configuration.reset();
    require(memory.tracked.live == 0, "resolved block releases");
    for (std::uint64_t cap = 0; cap < needed; ++cap) {
        WorkBudget work(cap);
        auto result = NavigationConfigurationBuilder()
                          .common(common, {1, 1})
                          .requestPolicy({})
                          .resolve({2, 1}, limits, work, memory);
        require(!result.configuration
                    && (result.status == ConfigurationStatus::workLimit
                        || result.movementIssue == MovementCatalogueStatus::workLimit)
                    && memory.tracked.live == 0,
                "each resolution grant prefix refuses atomically");
    }
    {
        WorkBudget exact(needed);
        auto r = NavigationConfigurationBuilder()
                     .common(common, {1, 1})
                     .requestPolicy({})
                     .resolve({2, 1}, limits, exact, memory);
        require(r.configuration && exact.used() == needed, "exact configuration grant succeeds");
    }
    for (std::size_t i = 0; i < allocations; ++i) {
        memory.tracked.successfulLimit = memory.tracked.allocations + i;
        WorkBudget work(credits);
        auto r = NavigationConfigurationBuilder()
                     .common(common, {1, 1})
                     .requestPolicy({})
                     .resolve({2, 1}, limits, work, memory);
        memory.tracked.successfulLimit = std::numeric_limits<std::size_t>::max();
        require(!r.configuration && r.status == ConfigurationStatus::allocationFailure
                    && memory.tracked.live == 0,
                "each owned configuration allocation failure releases the quota and weight block");
    }
    auto none = limits;
    none.maximumFollowingBytes = 0;
    WorkBudget work(credits);
    require(NavigationConfigurationBuilder()
                    .common(common, {1, 1})
                    .requestPolicy({})
                    .resolve({2, 1}, none, work, memory)
                    .status
                == ConfigurationStatus::memoryLimit,
            "resolution bytes bounded independently of collections");
    {
        NavigationConfigurationBuilder builder;
        builder.common(common, {1, 1}).requestPolicy({});
        memory.armed = true;
        memory.allocate = [&] { static_cast<void>(builder.resolve({3, 1}, limits, work, memory)); };
        auto reentered = builder.resolve({2, 1}, limits, work, memory);
        require(!reentered.configuration && reentered.status == ConfigurationStatus::invalidSettings
                    && memory.tracked.live == 0,
                "configuration allocator reentry cannot publish borrowed/partial weights");
    }
    for (bool persistent : {false, true}) {
        Fixture f(persistent);
        const auto live = f.memory.tracked.live;
        WorkBudget grant(credits);
        f.memory.tracked.successfulLimit = f.memory.tracked.allocations + 2;
        f.memory.armed = true;
        f.memory.retire = [&] { f.cancel(); };
        const auto result = f.follow(grant);
        f.memory.tracked.successfulLimit = std::numeric_limits<std::size_t>::max();
        require(!result.committed && result.status == NavigationAdmissionStatus::refused
                    && !f.prepared() && !f.host.snapshot().owner && f.memory.tracked.live < live,
                "failed policy retirement cancellation settles before any publication");
    }
    for (bool persistent : {false, true}) {
        Fixture f(persistent);
        const auto* guide = f.prepared();
        const auto live = f.memory.tracked.live;
        WorkBudget all(credits);
        auto p = f.input();
        auto baseline = PathFollowingBuilder()
                            .steering(f.registry, *f.configuration.values().steering)
                            .settings(f.configuration.values().following->selection)
                            .weights(f.configuration.values().following->weights)
                            .checks(f.configuration.values().checks)
                            .permissions(p.permissions)
                            .build(*guide, *f.world, p.policy, 65536, all, f.memory);
        const auto need = all.used();
        baseline.policy.reset();
        for (std::uint64_t cap = 0; cap < need; ++cap) {
            WorkBudget shortWork(cap);
            const auto r = f.follow(shortWork);
            require(
                !r.committed && r.status == NavigationAdmissionStatus::refused
                    && f.prepared() == guide && f.memory.tracked.live == live,
                "each insufficient policy construction grant preserves guide and releases scratch");
        }
        f.memory.tracked.refuse = true;
        WorkBudget failing(credits);
        auto refused = f.follow(failing);
        f.memory.tracked.refuse = false;
        require(!refused.committed && refused.problem.movement == MovementStatus::allocationFailure
                    && f.prepared() == guide && f.memory.tracked.live == live,
                "upstream failure does not transfer or actuate");
        std::weak_ptr<const SteeringRegistry> life = f.registry;
        require(f.follow(f.executionWork).committed, "fresh explicit grant after refusal");
        f.registry.reset();
        require(!life.expired(), "execution pins registry");
        f.finish();
    }
}

constexpr SourceRevision crowdFrame{80, 1};
constexpr PathAvoidanceSettings avoidanceSettings{crowdFrame, 1e-6, 4, 12};

AvoidancePopulation population(const MovementObservation& self,
                               WorkBudget& work,
                               std::pmr::memory_resource& memory,
                               std::uint64_t revision,
                               std::optional<Vec3> peer = {},
                               double horizon = 4,
                               SourceRevision frame = crowdFrame,
                               std::optional<MovementObservation> engaged = {},
                               double maximumActorSpeed = 1) {
    const auto envelope = [](Vec3 point) {
        constexpr Vec3 half{.1, .1, .1};
        return *Aabb::fromCorners(point - half, point + half);
    };
    std::vector<NeighborObservation> observations{
        {self, envelope(self.state.position), NeighborKnowledge::linearVelocity, {}}};
    if (engaged)
        observations.push_back(
            {*engaged, envelope(engaged->state.position), NeighborKnowledge::linearVelocity, {}});
    if (peer)
        observations.push_back(
            {{{engaged ? 3u : 2u}, self.source, 1, self.time, {*peer, {}, {}, 0}, {}},
             envelope(*peer),
             NeighborKnowledge::positionOnly,
             {}});
    const auto snapshot = NeighborPopulationBuilder()
                              .observations(observations)
                              .build({{81, revision},
                                      frame,
                                      self.time,
                                      self.time,
                                      Aabb::fromCorners({-30, -30, -30}, {30, 30, 30})},
                                     {observations.size(), 2, 65536},
                                     work,
                                     memory);
    require(snapshot.status == NeighborStatus::ready && snapshot.source,
            "publish current neighbors");
    const auto result = AvoidancePopulation::prepare(
        snapshot.source,
        {horizon, maximumActorSpeed, .25, .04, {0, 1, 0}, 1e-10, 1e-5, 1e-9},
        work);
    require(result.status == NeighborStatus::ready && result.population,
            "prepare one shared population");
    return *result.population;
}
AvoidancePopulation population(Fixture& fixture,
                               std::uint64_t revision,
                               std::optional<Vec3> peer = {},
                               double horizon = 4,
                               SourceRevision frame = crowdFrame,
                               std::optional<MovementObservation> engaged = {},
                               double maximumActorSpeed = 1) {
    return population(fixture.host.observe({1}, fixture.actual),
                      fixture.setup,
                      fixture.memory,
                      revision,
                      peer,
                      horizon,
                      frame,
                      engaged,
                      maximumActorSpeed);
}

void avoidanceConfiguration() {
    Memory memory;
    WorkBudget work(credits);
    auto common = settings();
    NavigationOverrides profile;
    profile.following = common.following;
    profile.following->selection.avoidance = avoidanceSettings;
    const auto resolve = [&] {
        return NavigationConfigurationBuilder()
            .common(common, {60, 1})
            .profile(profile, {60, 2})
            .requestPolicy({})
            .resolve({61, 1}, limits, work, memory);
    };
    const auto configured = resolve();
    require(configured.configuration
                && configured.configuration->origins().following == ConfigurationOrigin::profile
                && configured.configuration->values().following->selection.avoidance->frame
                       == crowdFrame
                && !common.following->selection.avoidance,
            "one profile enables avoidance with the existing whole-section origin");
    common.following->selection.avoidance = PathAvoidanceSettings{{}, 1e-6, 4, 12};
    require(resolve().status == ConfigurationStatus::invalidSettings,
            "masked invalid avoidance settings are rejected");
    for (bool persistent : {false, true}) {
        Fixture fixture(persistent, 65536, steeringAlgorithms::seek, avoidanceSettings);
        const auto* guide = fixture.prepared();
        if (fixture.plan) {
            require(!fixture.plan->execution({72, 1})
                        && !fixture.plan->execution(fixture.execution, {72, 1}),
                    "active profile requires following in both plan overloads");
        } else
            require(fixture.session->admit({72, 1}, work).status
                        == NavigationAdmissionStatus::refused,
                    "session does not bypass the enabled profile");
        require(fixture.prepared() == guide && fixture.follow(work).committed,
                "the guide remains available to follow");
    }
}

void avoidanceJourneys() {
    for (bool persistent : {false, true}) {
        WorkBudget grant(credits);
        Fixture reference(persistent, 65536, steeringAlgorithms::seek, {}, !persistent, persistent);
        require(reference.follow(grant).committed, "ordinary steering reference");
        const auto preferred = reference.propose();
        require(preferred.command
                    && preferred.command->candidate().request().terminal.velocity.x > .4,
                "control prefers more forward speed");
        Fixture fixture(persistent,
                        65536,
                        steeringAlgorithms::seek,
                        avoidanceSettings,
                        !persistent,
                        persistent);
        require(fixture.follow(fixture.executionWork).committed,
                "avoidance uses the existing owner");
        const Vec3 peer{5.8, persistent ? 2. : 0., 0};
        std::uint64_t revisions{};
        Vec3 firstVelocity;
        for (unsigned tick = 0; tick < 100 && fixture.report().phase != ExecutionPhase::completed;
             ++tick) {
            const auto report = fixture.report();
            const bool boundary =
                report.phase == ExecutionPhase::ready || report.movementElapsed == 2;
            const auto proposal = [&] {
                if (!boundary)
                    return fixture.propose();
                const auto view = population(fixture, ++revisions, peer);
                const AvoidancePhaseInput input{view, 0};
                return fixture.propose(&input);
            }();
            require(proposal.command.has_value(), "fresh snapshot admits each phase");
            const auto& command = *proposal.command;
            if (command.kind() == MovementCommandKind::begin) {
                firstVelocity = command.candidate().request().terminal.velocity;
                require(firstVelocity.x > .3 && firstVelocity.x < .36
                            && firstVelocity.x
                                   < preferred.command->candidate().request().terminal.velocity.x,
                        "projected preference changes the planned junction velocity");
            }
            if (report.movementIndex == 0 && report.movementElapsed == 2)
                require((fixture.host.snapshot().state.velocity - firstVelocity).length() < 1e-6,
                        "host actually reached the projected junction velocity");
            const auto receipt = fixture.host.submit(command, fixture.actual);
            require(receipt.status == ExecutionReceiptStatus::applied,
                    "observed physical application");
            fixture.acknowledge(receipt);
        }
        require(
            revisions == 4 && fixture.report().phase == ExecutionPhase::completed
                && !fixture.host.snapshot().owner
                && (fixture.host.snapshot().state.position - fixture.source->states.back().position)
                           .length()
                       < 1e-6,
            "four borrowed snapshots through arrival and release");
        std::printf("avoidance %s snapshots=%llu junction_x=%.6f preparation_bytes=%zu\n",
                    persistent ? "volume-session" : "support-plan",
                    static_cast<unsigned long long>(revisions),
                    firstVelocity.x,
                    fixture.report().peakPreparationBytes);
    }
}

void avoidanceEpochs() {
    WorkBudget work(credits);
    Fixture missing(false, 65536, steeringAlgorithms::seek, avoidanceSettings);
    require(missing.follow(work).committed, "activate avoidance");
    const auto refused = missing.propose();
    require(!refused.command
                && refused.update.report.problem.movement == MovementStatus::missingData
                && !missing.host.snapshot().owner,
            "missing snapshot never starts a phase");

    Fixture wrong(false, 65536, steeringAlgorithms::seek, avoidanceSettings);
    require(wrong.follow(work).committed, "activate with an expected frame");
    const auto other = population(wrong, 1, {}, 4, {80, 2});
    const AvoidancePhaseInput wrongInput{other, 0};
    const auto mismatch = wrong.propose(&wrongInput);
    require(!mismatch.command
                && mismatch.update.report.problem.movement == MovementStatus::invalidInput,
            "incompatible frame refused");

    Fixture stale(true, 65536, steeringAlgorithms::seek, avoidanceSettings);
    require(stale.follow(work).committed, "activate under persistent ownership");
    const auto first = population(stale, 1);
    const AvoidancePhaseInput firstInput{first, 0};
    auto begin = stale.propose(&firstInput);
    require(begin.command.has_value(), "current snapshot starts");
    stale.acknowledge(stale.host.submit(*begin.command, stale.actual));
    for (unsigned tick = 0; tick < 30 && stale.report().movementElapsed < 2; ++tick) {
        const auto advance = stale.propose();
        require(advance.command.has_value(), "admitted phase needs no replacement snapshot");
        stale.acknowledge(stale.host.submit(*advance.command, stale.actual));
    }
    const auto expired = stale.propose(&firstInput);
    require(!expired.command && expired.update.report.problem.movement == MovementStatus::stale
                && expired.update.report.phase == ExecutionPhase::needsInterruption
                && stale.host.snapshot().owner,
            "stale transition preserves owner and requests interruption");
}

void avoidanceGeometry() {
    WorkBudget work(credits);
    Fixture fixture(false, 65536, steeringAlgorithms::seek, avoidanceSettings);
    const std::array<std::size_t, 1> fixed{1};
    auto input = fixture.input();
    input.permissions.fixedJunctions = fixed;
    require(fixture.plan->follow(fixture.execution, {72, 1}, input, work).committed,
            "profile admits fixed-junction setup");
    const auto view = population(fixture, 1, Vec3{1, 2, 0}, 2);
    const AvoidancePhaseInput request{view, 0};
    const auto result = fixture.propose(&request);
    require(!result.command && result.update.report.problem.movement == MovementStatus::unsupported
                && result.update.report.problem.refusal == MovementRefusal::coverage
                && result.update.report.policy && !result.update.report.policy->targetChanged
                && !fixture.host.snapshot().owner,
            "a locked trajectory still needs continuous separation");
}

void avoidanceResources() {
    auto settings = avoidanceSettings;
    settings.maximumNeighbors = 0;
    WorkBudget work(credits);
    Fixture fixture(false, 65536, steeringAlgorithms::seek, settings);
    require(fixture.follow(work).committed, "explicit zero-neighbor quota is valid configuration");
    const auto view = population(fixture, 1, Vec3{5.8, 2, 0});
    const AvoidancePhaseInput input{view, 0};
    const auto result = fixture.propose(&input);
    require(!result.command && result.update.report.problem.movement == MovementStatus::phaseLimit
                && !fixture.host.snapshot().owner,
            "zero capacity refuses a relevant neighbor without truncation");
}
// A serialized test scheduler for one active dependency, not a general
// coordinator. Admission, each tick, and retirement use O(1) work/storage.
class PairCoordination final : public ForceCoordination {
public:
    void bind(const ForceHost& host, const MovementExecution& execution) {
        require(!registration_.protectedUntil(), "the protected peer cannot be replaced");
        leaderHost_ = &host;
        leader_ = &execution;
    }

    const MovementPhasePermit& offer(const MovementObservation& follower,
                                     const MovementEngagement& engagement,
                                     SourceRevision population,
                                     std::optional<SourceRevision> contingency) {
        const auto& peer = engagement.observation();
        const MovementPhasePermit permit{{84, population.revision},
                                         population,
                                         crowdFrame,
                                         follower.body,
                                         follower.version,
                                         follower.time,
                                         2,
                                         peers_};
        require(registration_.offer(permit, follower) == MovementStatus::ready,
                "offer needs a fresh permit revision and an available registration");
        peers_[0] = {
            peer.body, *peer.owner, peer.version, engagement.receiptSequence(), 1e-6, contingency};
        offer_ = permit;
        return *offer_;
    }

    MovementStatus revoke(SourceRevision permit) noexcept {
        const auto status = registration_.revoke(permit);
        if (status == MovementStatus::ready
            && registration_.state() == CoordinationPermitState::idle)
            offer_.reset();
        return status;
    }

    CoordinationPermitState permitState() const noexcept {
        return registration_.state();
    }

    void stopPlan(std::optional<ForceStop> stop) {
        require(!registration_.protectedUntil(),
                "the scheduler cannot replace a protected contingency");
        window_.reset();
        stop_ = std::move(stop);
    }

    void windowPlan(ForceStopWindow window) {
        require(!registration_.protectedUntil(), "the scheduler cannot replace a protected window");
        stop_.reset();
        window_ = window;
    }

    const ForceStop* preparedStop() const {
        return stop_ ? &*stop_ : nullptr;
    }

    ExecutionProblem admit(const MovementCommand& command,
                           const MovementObservation& observation,
                           WorkContext& work) override {
        if (!command.coordination())
            return {};
        if (!work.work.consume(1))
            return {ExecutionIssue::movementFailure, MovementStatus::workLimit};
        const auto current = leader_->engagement();
        const auto configured = window_ ? std::optional(window_->revision())
                                : stop_ ? std::optional(stop_->description().revision)
                                        : std::nullopt;
        if (!offer_ || command.coordination() != offer_->revision || !current
            || leaderHost_->snapshot().version != peers_[0].observationVersion
            || leaderHost_->snapshot().time != observation.time
            || current->observation().owner != peers_[0].execution
            || current->receiptSequence() != peers_[0].receiptSequence
            || (peers_[0].contingency && peers_[0].contingency != configured))
            return stalePermit();
        const auto committed = registration_.commit(command, observation, work.work);
        if (committed != MovementStatus::ready)
            return {ExecutionIssue::movementFailure, committed};
        protectedSource_ = current->observation().source;
        protectedContingency_ = peers_[0].contingency.has_value();
        offer_.reset();
        return {};
    }

    ExecutionProblem advance(const MovementCommand& command,
                             const MovementObservation& observation,
                             double next,
                             WorkContext& work,
                             const MovementObservation* preparedPeer) override {
        const auto until = registration_.protectedUntil();
        if (!until)
            return command.coordination() ? stalePermit() : ExecutionProblem{};
        if (!work.work.consume(1))
            return {ExecutionIssue::movementFailure, MovementStatus::workLimit};
        const auto peer = preparedPeer ? *preparedPeer : leaderHost_->snapshot();
        if (next > *until || peer.source != protectedSource_)
            return stalePermit();
        if (observation.body.value == peer.body.value)
            return observation.source == protectedSource_ ? ExecutionProblem{} : stalePermit();
        if (!registration_.matches(command, observation) || next != peer.time)
            return stalePermit();
        return {};
    }

    std::optional<double>
    protectUntil(const MovementObservation& observation) const noexcept override {
        if (leaderHost_ && observation.body.value == leaderHost_->snapshot().body.value)
            return registration_.protectedUntil();
        return {};
    }

    const ForceStop* contingency(const MovementObservation& observation,
                                 std::optional<double> selected,
                                 WorkBudget& work) const noexcept override {
        if (!protectUntil(observation) || !protectedContingency_)
            return nullptr;
        return window_ ? window_->select(observation.time, selected, work) : &*stop_;
    }

    void completed(const MovementCommand& command,
                   const MovementObservation& observation) noexcept override {
        registration_.complete(command, observation, 1e-6, 1e-6);
    }

private:
    static ExecutionProblem stalePermit() {
        return {ExecutionIssue::movementFailure, MovementStatus::stale};
    }

    const ForceHost* leaderHost_{};
    const MovementExecution* leader_{};
    std::array<MovementPhasePeer, 1> peers_{};
    std::optional<MovementPhasePermit> offer_;
    CoordinationPermitRegistration registration_{84};
    SourceRevision protectedSource_{};
    bool protectedContingency_{};
    std::optional<ForceStop> stop_;
    std::optional<ForceStopWindow> window_;
};

struct Crossing {
    PairCoordination coordination;
    Fixture follower;
    SceneWorld leaderWorld;
    MovementState first, last;
    WorkBudget leaderWork{credits}, leaderPhysics{credits};
    WorkContext actual;
    ForceHost host;
    std::optional<MovementExecution> leader;

    Crossing(bool ground,
             double duration,
             std::size_t goal = 2,
             PathAvoidanceSettings settings = avoidanceSettings,
             bool followerCapable = true,
             double startZ = -2,
             double endZ = 2)
        : follower(!ground,
                   65536,
                   steeringAlgorithms::seek,
                   settings,
                   ground,
                   !ground && goal == 2,
                   goal,
                   followerCapable ? &coordination : nullptr),
          leaderWorld(BoxBodyWorld{{2},
                                   follower.world->revision(),
                                   follower.world->gravity(),
                                   {.1, .1, .1},
                                   ground,
                                   0,
                                   20},
                      ground ? std::vector<Platform>{{-5, 10, -5, 10}} : std::vector<Platform>{}),
          first{{1, ground ? 0. : 2., startZ}, {}, follower.source->states[0].support, 0},
          last{{1, first.position.y, endZ}, {}, first.support, 0},
          actual{leaderPhysics, follower.memory},
          host(leaderWorld,
               leaderWorld,
               {2},
               first,
               {2,
                1000,
                20,
                20,
                1e-7,
                1e-7,
                1e-7,
                65536,
                ground ? ForceConstraint::support : ForceConstraint::freeSpace,
                1e-7},
               &coordination) {
        leaderWorld.domain = follower.world->domain;
        const auto model = follower.source->model;
        const auto prepared = prepareMovement(*model,
                                              {first, last, {2}, duration},
                                              leaderWorld,
                                              {65536, 1e-7, 1e-7},
                                              leaderWork,
                                              follower.memory);
        require(prepared.status == MovementStatus::ready && prepared.candidate,
                "leader trajectory prepared by the real model");
        leader.emplace(model,
                       *prepared.candidate,
                       leaderWorld,
                       MovementExecutionSettings{1e-6, 1e-6, 1e-6, .125, 65536},
                       SourceRevision{83, 1},
                       leaderWork,
                       follower.memory);
        coordination.bind(host, *leader);
        require(follower.follow(follower.executionWork).committed,
                "follower owns its planned route");
    }

    void begin(bool unresolved = false) {
        require(!leader->engagement(), "no engagement before begin");
        const auto command = leader->propose(host.observe({2}, actual), .125);
        require(command.command && !leader->engagement(), "pending command has no engagement");
        if (unresolved) {
            leader->acknowledge({command.command->execution(),
                                 command.command->sequence(),
                                 ExecutionReceiptStatus::unknown,
                                 {},
                                 {}});
            require(!leader->engagement() && leader->pending(),
                    "unknown receipt keeps the barrier");
        }
        applyLeader(*command.command);
        require(leader->engagement().has_value(), "applied begin exposes an engagement");
    }

    void applyLeader(const MovementCommand& command) {
        const auto receipt = host.submit(command, actual);
        require(receipt.status == ExecutionReceiptStatus::applied,
                "leader applies the scheduled command");
        leader->acknowledge(receipt);
    }

    void applyFollower(const MovementCommand& command) {
        const auto receipt = follower.host.submit(command, follower.actual);
        require(receipt.status == ExecutionReceiptStatus::applied,
                "follower applies the scheduled command");
        follower.acknowledge(receipt);
    }

    const ForceStop*
    prepareStop(double switchOffset, double coverage = 2, SourceRevision revision = {85, 1}) {
        const auto engagement = leader->engagement();
        require(engagement.has_value(), "stop preparation needs an applied leader phase");
        coordination.stopPlan(
            host.prepareStop(*engagement, revision, switchOffset, coverage, actual));
        const auto* result = coordination.preparedStop();
        require(result != nullptr, "stop and subsequent rest are physically prepared");
        return result;
    }

    ExecutionProposal proposeWith(const MovementEngagement& engagement,
                                  std::uint64_t revision,
                                  std::optional<Vec3> external = {},
                                  bool stale = false,
                                  bool permitProvided = true,
                                  const MovementContingency* contingency = nullptr,
                                  const MovementContingencyWindow* window = nullptr) {
        auto observed = host.observe({2}, actual);
        if (stale)
            ++observed.version;
        const auto view = population(follower, revision, external, 4, crowdFrame, observed, 5);
        const std::array entries{AvoidanceCommitment{1, engagement, 1e-6, contingency, window}};
        const auto* permit = permitProvided
                                 ? &coordination.offer(follower.host.snapshot(),
                                                       engagement,
                                                       view.source()->description().revision,
                                                       entries.front().contingencyRevision())
                                 : nullptr;
        const AvoidancePhaseInput input{view, 0, entries, permit};
        return follower.propose(&input);
    }
};

void coordinationCrossing(bool reportMetrics = true) {
    for (bool ground : {true, false}) {
        Crossing crossing(ground, 4);
        crossing.begin();
        auto& follower = crossing.follower;
        Fixture independent(
            !ground, 65536, steeringAlgorithms::seek, avoidanceSettings, ground, !ground, 2);
        require(independent.follow(independent.executionWork).committed,
                "independent control route");
        const auto peer = crossing.host.snapshot();
        const auto ordinary = population(independent, 1, {}, 4, crowdFrame, peer, 5);
        const AvoidancePhaseInput ordinaryInput{ordinary, 0};
        const auto blocked = independent.propose(&ordinaryInput);
        require(!blocked.command
                    && blocked.update.report.problem.movement == MovementStatus::refused,
                "full independent responsibility cannot admit the crossing");

        const auto started = crossing.proposeWith(*crossing.leader->engagement(), 1);
        require(started.command && started.command->kind() == MovementCommandKind::begin,
                "the receipt-backed tube permits the first crossing phase");
        crossing.applyFollower(*started.command);
        double minimum =
            (crossing.host.snapshot().state.position - follower.host.snapshot().state.position)
                .length();
        for (unsigned step = 0; step < 32; ++step) {
            if (step == 16) {
                const auto committed = crossing.leader->engagement();
                require(committed && committed->observation().time == 2
                            && committed->remaining() == 2,
                        "mid-phase observation anchors the exact remaining interval");
                const auto transition = crossing.proposeWith(*committed, 2);
                require(transition.command
                            && transition.command->kind() == MovementCommandKind::transition,
                        "the second phase consumes the newer applied commitment");
                crossing.applyFollower(*transition.command);
            }
            // The test host schedules both steps on the same clock and
            // publishes their observations only after both succeed.
            const auto a =
                crossing.leader->propose(crossing.host.observe({2}, crossing.actual), .125);
            const auto b = follower.propose();
            require(a.command && b.command && !crossing.leader->engagement(),
                    "two scheduled advances");
            crossing.applyLeader(*a.command);
            crossing.applyFollower(*b.command);
            const auto observedA = crossing.host.snapshot(), observedB = follower.host.snapshot();
            require(observedA.time == observedB.time, "the scheduled phase clocks agree");
            minimum =
                std::min(minimum, (observedA.state.position - observedB.state.position).length());
        }
        const auto observedA = crossing.host.snapshot(), observedB = follower.host.snapshot();
        require(crossing.leader->report().phase == ExecutionPhase::completed
                    && follower.report().phase == ExecutionPhase::completed
                    && !crossing.leader->engagement() && !observedA.owner && !observedB.owner
                    && (observedA.state.position - crossing.last.position).length() < 1e-6
                    && (observedB.state.position - follower.source->states[2].position).length()
                           < 1e-6
                    && minimum > .65,
                "both agents complete with observed separation and release");
        if (reportMetrics)
            std::printf("coordinated %s minimum_sample_gap=%.6f follower_peak=%zu\n",
                        ground ? "support" : "volume",
                        minimum,
                        follower.report().peakPreparationBytes);
    }
}

void coordinationGeometry() {
    Crossing simultaneous(true, 2, 1);
    simultaneous.begin();
    const auto collision = simultaneous.proposeWith(*simultaneous.leader->engagement(), 1);
    require(!collision.command
                && collision.update.report.problem.movement == MovementStatus::unsupported
                && collision.update.report.problem.refusal == MovementRefusal::coverage
                && !simultaneous.follower.host.snapshot().owner,
            "identical midpoint arrival times refuse the otherwise prepared phase");
    Crossing outside(true, 4, 1);
    outside.begin();
    const auto blocked = outside.proposeWith(*outside.leader->engagement(), 1, Vec3{1, 0, 0});
    require(!blocked.command
                && blocked.update.report.problem.movement == MovementStatus::unsupported
                && !outside.follower.host.snapshot().owner,
            "a separate actor with unknown velocity still blocks the trajectory");
}

void coordinationReceipts() {
    Crossing crossing(true, 4);
    crossing.begin(true);
    const auto phase = crossing.leader->engagement();
    require(phase && phase->receiptSequence() == 1
                && phase->observation().owner == SourceRevision{83, 1} && phase->remaining() == 4,
            "first applied receipt supplies the observed identity and phase duration");
    const auto bounds = phase->bounds(0, 4, crossing.actual);
    require(bounds.status == MovementStatus::ready && bounds.bounds
                && bounds.bounds->classify(crossing.first.position) == PointRelation::inside
                && bounds.bounds->classify(crossing.last.position) == PointRelation::inside,
            "whole engagement bound includes both endpoints");
    require(phase->bounds(0, std::nextafter(4., 5.), crossing.actual).status
                == MovementStatus::invalidInput,
            "bounds never extend the admitted phase");
    crossing.leader->requestInterruption();
    require(!crossing.leader->engagement(), "interruption request stops export of new commitments");
    const auto stop = crossing.leader->propose(crossing.host.observe({2}, crossing.actual), .125);
    require(stop.command && stop.command->kind() == MovementCommandKind::interrupt,
            "original authority still issues the stop");
    const auto pending = crossing.host.submit(*stop.command, crossing.actual);
    require(pending.status == ExecutionReceiptStatus::unknown,
            "host acknowledges a stop only after the safety step");
    crossing.leader->acknowledge(pending);
    require(!crossing.leader->engagement() && crossing.leader->pending(),
            "an unknown stop result does not export a new engagement");
    crossing.host.safetyTick(.125, crossing.actual);
    const auto applied = crossing.host.reconcile(
        stop.command->execution(), stop.command->sequence(), crossing.actual);
    require(applied.status == ExecutionReceiptStatus::applied,
            "stop reconciled from observed rest");
    crossing.leader->acknowledge(applied);
    require(crossing.leader->report().phase == ExecutionPhase::interrupted
                && !crossing.leader->engagement(),
            "observed stop does not export an engagement");
}

void coordinationEpochs() {
    Crossing stale(true, 4);
    stale.begin();
    const auto mismatch = stale.proposeWith(*stale.leader->engagement(), 1, {}, true);
    require(!mismatch.command && mismatch.update.report.problem.movement == MovementStatus::stale,
            "a commitment must match the snapshot observation version");
    Crossing shortPeer(true, 1.5, 1);
    shortPeer.begin();
    const auto tooShort = shortPeer.proposeWith(*shortPeer.leader->engagement(), 1);
    require(!tooShort.command
                && tooShort.update.report.problem.movement == MovementStatus::unsupported
                && tooShort.update.report.problem.refusal == MovementRefusal::duration,
            "a partial peer phase never admits a longer follower phase");
}

void coordinationResources() {
    auto limits = avoidanceSettings;
    limits.maximumNeighbors = 0;
    Crossing bounded(true, 4, 1, limits);
    bounded.begin();
    const auto phase = bounded.leader->engagement();
    const auto tooMany = bounded.proposeWith(*phase, 1);
    require(!tooMany.command
                && tooMany.update.report.problem.movement == MovementStatus::phaseLimit,
            "commitment storage obeys the profile's explicit neighbor quota");
    WorkBudget empty(0);
    WorkContext work{empty, bounded.follower.memory};
    const auto exhausted = phase->bounds(0, 1, work);
    require(exhausted.status == MovementStatus::workLimit && !exhausted.bounds && empty.used() == 0,
            "peer bounds share the supplied cumulative budget");
}

void coordinationPermit() {
    Crossing missing(true, 4, 1);
    missing.begin();
    const auto unbound = missing.proposeWith(*missing.leader->engagement(), 1, {}, false, false);
    require(!unbound.command
                && unbound.update.report.problem.movement == MovementStatus::missingData,
            "a peer commitment needs an explicit permit before the kernel issues a command");

    for (bool capable : {true, false}) {
        Crossing crossing(true, 4, 1, avoidanceSettings, capable);
        crossing.begin();
        auto& follower = crossing.follower;
        const auto proposed = crossing.proposeWith(*crossing.leader->engagement(), 1);
        require(proposed.command && proposed.command->coordination() == SourceRevision{84, 1},
                "the command carries the admission permit");
        if (capable) {
            const auto tick = crossing.leader->propose(crossing.host.snapshot(), .125);
            require(tick.command.has_value(), "peer advances between proof and effect");
            crossing.applyLeader(*tick.command);
        }
        const auto before = follower.host.snapshot();
        const auto result = follower.host.submit(*proposed.command, follower.actual);
        require(result.status == ExecutionReceiptStatus::declined
                    && result.problem.movement
                           == (capable ? MovementStatus::stale : MovementStatus::unsupported)
                    && follower.host.appliedCommands == 0
                    && follower.host.snapshot().version == before.version
                    && follower.host.snapshot().state == before.state
                    && !follower.host.snapshot().owner,
                "a stale permit or absent capability declines before any physical effect");
        follower.acknowledge(result);
        require(follower.report().problem.movement == result.problem.movement,
                "the ordered refusal reaches the existing execution owner");
    }
}

void coordinationPermitReceipt() {
    Crossing crossing(true, 4, 1);
    crossing.begin();
    auto& follower = crossing.follower;
    const auto begin = crossing.proposeWith(*crossing.leader->engagement(), 1);
    require(begin.command.has_value(), "coordinated begin");
    const auto applied = follower.host.submit(*begin.command, follower.actual);
    require(applied.status == ExecutionReceiptStatus::applied
                && applied.coordination == begin.command->coordination(),
            "an applied receipt confirms the exact permit");
    auto wrong = applied;
    wrong.coordination.reset();
    follower.acknowledge(wrong);
    require(follower.report().problem.issue == ExecutionIssue::invalidReceipt
                && !follower.propose().command,
            "a missing permit on an applied receipt keeps reconciliation pending");
    wrong.coordination = SourceRevision{84, 2};
    follower.acknowledge(wrong);
    require(follower.report().problem.issue == ExecutionIssue::invalidReceipt
                && !follower.propose().command,
            "a different permit cannot acknowledge the pending effect");
    const auto retried = follower.host.submit(*begin.command, follower.actual);
    require(follower.host.appliedCommands == 1 && retried.coordination == applied.coordination,
            "retry obtains the original receipt without replaying motion");
    follower.acknowledge(retried);
    const auto tick = follower.propose();
    require(tick.command && tick.command->coordination() == applied.coordination,
            "the active phase retains the permit after correct reconciliation");
}

void coordinationProtectedStop(bool revoke = false) {
    for (const bool ground : {true, false}) {
        Crossing crossing(ground, 4, 1);
        crossing.begin();
        auto& follower = crossing.follower;
        const auto begin = crossing.proposeWith(*crossing.leader->engagement(), 1);
        require(begin.command.has_value(), "dependent starts a protected phase");
        crossing.applyFollower(*begin.command);
        for (unsigned i = 0; i < 4; ++i) {
            const auto a = crossing.leader->propose(crossing.host.snapshot(), .125);
            const auto b = follower.propose();
            require(a.command && b.command, "initial synchronized steps");
            crossing.applyLeader(*a.command);
            crossing.applyFollower(*b.command);
        }
        require(crossing.host.snapshot().state.velocity.length() > 0, "peer is already moving");
        if (revoke) {
            require(crossing.coordination.revoke(*begin.command->coordination())
                            == MovementStatus::ready
                        && crossing.coordination.permitState() == CoordinationPermitState::retiring
                        && crossing.coordination.protectUntil(crossing.host.snapshot()) == 2,
                    "retiring the permit preserves protection for the moving peer");
        }
        crossing.leader->requestInterruption();
        const auto stop = crossing.leader->propose(crossing.host.snapshot(), .125);
        require(stop.command && stop.command->kind() == MovementCommandKind::interrupt,
                "peer requests interruption through its existing owner");
        const auto waiting = crossing.host.submit(*stop.command, crossing.actual);
        require(waiting.status == ExecutionReceiptStatus::unknown, "interruption not applied");
        crossing.leader->acknowledge(waiting);
        const auto reconcile = [&] {
            return crossing.host.reconcile(
                stop.command->execution(), stop.command->sequence(), crossing.actual);
        };
        double minimum = std::numeric_limits<double>::max();
        for (unsigned i = 4; i < 16; ++i) {
            const auto b = follower.propose();
            require(b.command.has_value(), "dependent advances during peer's pending stop");
            crossing.host.safetyTick(.125, crossing.actual);
            require(reconcile().status == ExecutionReceiptStatus::unknown,
                    "continuing the admitted path does not acknowledge the stop");
            if (i == 15) {
                const auto boundary = crossing.host.snapshot();
                require(boundary.time == 2 && boundary.state.velocity.length() > 0,
                        "peer reaches the boundary while still moving");
                crossing.host.safetyTick(.125, crossing.actual);
                require(crossing.host.snapshot().version == boundary.version
                            && crossing.host.snapshot().time == boundary.time
                            && crossing.host.snapshot().state == boundary.state
                            && reconcile().status == ExecutionReceiptStatus::unknown,
                        "deadline without dependent completion causes no next effect");
            }
            crossing.applyFollower(*b.command);
            const auto a = crossing.host.snapshot(), dependent = follower.host.snapshot();
            require(a.time == dependent.time, "both observed times agree after the scheduled step");
            minimum = std::min(minimum, (a.state.position - dependent.state.position).length());
        }
        require(follower.report().phase == ExecutionPhase::completed && minimum > .65
                    && crossing.coordination.permitState() == CoordinationPermitState::idle
                    && !crossing.coordination.protectUntil(crossing.host.snapshot()),
                "protected dependent completes with physical separation");
        const auto before = crossing.host.snapshot();
        for (unsigned i = 0; i < 8 && crossing.host.stopping(); ++i)
            crossing.host.safetyTick(.125, crossing.actual);
        const auto settled = reconcile();
        require(settled.status == ExecutionReceiptStatus::applied && settled.observation
                    && settled.observation->state.velocity == Vec3{}
                    && settled.observation->state.position != before.state.position
                    && settled.observation->time > before.time,
                "after dependency retirement the peer really decelerates before settling");
        crossing.leader->acknowledge(settled);
        require(crossing.leader->report().phase == ExecutionPhase::interrupted,
                "physical stop is reconciled by the same owner");
    }
}

void coordinationRevokeOffer() {
    Crossing crossing(true, 4, 1);
    crossing.begin();
    auto& follower = crossing.follower;
    const auto engagement = *crossing.leader->engagement();
    const auto offered = crossing.proposeWith(engagement, 1);
    require(offered.command && offered.command->coordination(), "an offered departure is pending");
    const auto& command = *offered.command;
    const auto permit = *command.coordination();
    const auto before = follower.host.snapshot();
    require(crossing.coordination.revoke({permit.identity, permit.revision + 1})
                    == MovementStatus::stale
                && crossing.coordination.permitState() == CoordinationPermitState::offered,
            "a different revision cannot retire the live offer");
    require(crossing.coordination.revoke(permit) == MovementStatus::ready
                && crossing.coordination.revoke(permit) == MovementStatus::ready
                && crossing.coordination.permitState() == CoordinationPermitState::idle
                && !crossing.coordination.protectUntil(crossing.host.snapshot()),
            "repeated removal of an unapplied offer leaves no protection");
    const auto declined = follower.host.submit(command, follower.actual);
    require(declined.status == ExecutionReceiptStatus::declined
                && declined.problem.movement == MovementStatus::stale
                && follower.host.appliedCommands == 0
                && follower.host.snapshot().version == before.version
                && follower.host.snapshot().state == before.state
                && !follower.host.snapshot().owner,
            "revoked departure is refused without changing the observed body");
    follower.acknowledge(
        {command.execution(), command.sequence(), ExecutionReceiptStatus::unknown, {}, {}});
    require(!follower.propose().command
                && follower.report().phase == ExecutionPhase::awaitingReceipt,
            "a lost refusal remains unresolved until the original result is read");
    follower.acknowledge(
        follower.host.reconcile(command.execution(), command.sequence(), follower.actual));
    require(follower.report().authority == ExecutionAuthority::notOwned
                && follower.report().problem.movement == MovementStatus::stale,
            "the original no-effect receipt resolves the pending command");
    bool reused = true;
    try {
        crossing.coordination.offer(before, engagement, {permit.identity, permit.revision}, {});
    } catch (const std::runtime_error&) {
        reused = false;
    }
    require(!reused, "a retired permit identity cannot be issued again");
    const auto& next =
        crossing.coordination.offer(before, engagement, {permit.identity, permit.revision + 1}, {});
    require(next.revision.revision > permit.revision
                && crossing.coordination.revoke(permit) == MovementStatus::stale
                && crossing.coordination.permitState() == CoordinationPermitState::offered,
            "a fresh offer cannot be closed by a delayed revocation of its predecessor");
}

void coordinationRevokeReceipts() {
    Crossing crossing(false, 4, 1);
    crossing.begin();
    auto& follower = crossing.follower;
    const auto begin = crossing.proposeWith(*crossing.leader->engagement(), 1);
    require(begin.command && begin.command->coordination(), "pending coordinated departure");
    const auto& command = *begin.command;
    const auto permit = *command.coordination();
    const auto applied = follower.host.submit(command, follower.actual);
    require(applied.status == ExecutionReceiptStatus::applied, "host applied the departure");
    follower.acknowledge(
        {command.execution(), command.sequence(), ExecutionReceiptStatus::unknown, {}, {}});
    require(crossing.coordination.revoke(permit) == MovementStatus::ready
                && crossing.coordination.revoke(permit) == MovementStatus::ready
                && crossing.coordination.permitState() == CoordinationPermitState::retiring
                && !follower.propose().command
                && crossing.coordination.protectUntil(crossing.host.snapshot()) == 2,
            "a lost applied receipt retains the protection during revocation");
    auto falseBoundary = follower.host.snapshot();
    falseBoundary.time = 2;
    crossing.coordination.completed(command, falseBoundary);
    require(crossing.coordination.permitState() == CoordinationPermitState::retiring,
            "the clock alone cannot settle the protected phase at a wrong pose");
    const auto replay = follower.host.submit(command, follower.actual);
    require(replay.status == ExecutionReceiptStatus::applied && replay.coordination == permit
                && follower.host.appliedCommands == 1,
            "replaying the original identifier returns its applied receipt after revocation");
    follower.acknowledge(replay);
    for (unsigned i = 0; i < 16; ++i) {
        const auto a = crossing.leader->propose(crossing.host.snapshot(), .125);
        const auto b = follower.propose();
        require(a.command && b.command && b.command->coordination() == permit,
                "both physically scheduled advances remain possible");
        crossing.applyLeader(*a.command);
        if (i + 1 < 16) {
            crossing.applyFollower(*b.command);
            continue;
        }
        const auto terminal = follower.host.submit(*b.command, follower.actual);
        require(terminal.status == ExecutionReceiptStatus::applied && terminal.observation
                    && !terminal.observation->owner && terminal.observation->time == 2,
                "the host observed the terminal boundary");
        follower.acknowledge(
            {terminal.execution, terminal.sequence, ExecutionReceiptStatus::unknown, {}, {}});
        require(follower.report().phase == ExecutionPhase::awaitingReceipt
                    && !follower.propose().command
                    && crossing.coordination.permitState() == CoordinationPermitState::idle
                    && !crossing.coordination.protectUntil(crossing.host.snapshot()),
                "physical release settles protection while the owner's transport remains pending");
        follower.acknowledge(
            follower.host.reconcile(terminal.execution, terminal.sequence, follower.actual));
    }
    require(follower.report().phase == ExecutionPhase::completed && follower.host.physicsSteps == 16
                && follower.host.appliedCommands == 17,
            "the dependent observes its arrival without a repeated effect");
}

void coordinationRevokeEpochs() {
    Crossing crossing(true, 4, 1);
    crossing.begin();
    const auto begin = crossing.proposeWith(*crossing.leader->engagement(), 1);
    require(begin.command && begin.command->coordination(), "pending coordinated departure");
    crossing.applyFollower(*begin.command);
    require(crossing.coordination.revoke(*begin.command->coordination()) == MovementStatus::ready,
            "policy can retire the applied permit before a physical edit");
    const auto a = crossing.leader->propose(crossing.host.snapshot(), .125);
    const auto b = crossing.follower.propose();
    require(a.command && b.command, "synchronized physical prefix");
    crossing.applyLeader(*a.command);
    crossing.applyFollower(*b.command);
    crossing.leader->requestInterruption();
    const auto stop = crossing.leader->propose(crossing.host.snapshot(), .125);
    require(stop.command.has_value(), "the existing leader owns interruption");
    crossing.leader->acknowledge(crossing.host.submit(*stop.command, crossing.actual));
    const auto before = crossing.host.snapshot();
    crossing.leaderWorld.physics.version = {before.source.identity, before.source.revision + 1};
    bool stale = false;
    try {
        crossing.host.safetyTick(.125, crossing.actual);
    } catch (const std::runtime_error&) {
        stale = crossing.host.physicsProblem().movement == MovementStatus::stale;
    }
    const auto pending = crossing.host.reconcile(
        stop.command->execution(), stop.command->sequence(), crossing.actual);
    require(stale && pending.status == ExecutionReceiptStatus::unknown
                && crossing.host.snapshot().state == before.state
                && crossing.host.snapshot().version == before.version
                && crossing.host.snapshot().time == before.time
                && crossing.coordination.permitState() == CoordinationPermitState::retiring,
            "a physical revision blocks unsafe continuation without silently freeing protection");
}

void coordinationRevokeResources() {
    Crossing reference(true, 4, 1);
    reference.begin();
    const auto offered = reference.proposeWith(*reference.leader->engagement(), 1);
    require(offered.command.has_value(), "measure an actual coordinated begin");
    const auto workBefore = reference.follower.physics.used();
    reference.applyFollower(*offered.command);
    const auto exact = reference.follower.physics.used() - workBefore;
    require(exact > 1, "the admission budget includes physical preparation");

    Crossing crossing(true, 4, 1);
    crossing.begin();
    auto& follower = crossing.follower;
    const auto attempt = crossing.proposeWith(*crossing.leader->engagement(), 1);
    require(attempt.command && attempt.command->coordination(), "budgeted coordinated begin");
    const auto before = follower.host.snapshot();
    const auto live = follower.memory.tracked.live;
    WorkBudget shortWork(exact - 1);
    WorkContext shortGrant{shortWork, follower.memory};
    const auto declined = follower.host.submit(*attempt.command, shortGrant);
    require(declined.status == ExecutionReceiptStatus::declined
                && declined.problem.movement == MovementStatus::workLimit && shortWork.exhausted()
                && follower.host.appliedCommands == 0
                && follower.host.snapshot().version == before.version
                && follower.memory.tracked.live == live
                && crossing.coordination.permitState() == CoordinationPermitState::offered
                && !crossing.coordination.protectUntil(crossing.host.snapshot()),
            "the last admission credit is required before binding protection or effects");
    require(crossing.coordination.revoke(*attempt.command->coordination()) == MovementStatus::ready
                && crossing.coordination.permitState() == CoordinationPermitState::idle
                && follower.memory.tracked.live == live,
            "revocation of a quota-refused offer retains no scratch");
    std::printf("permit registration bytes=%zu admission_work=%llu\n",
                sizeof(CoordinationPermitRegistration),
                static_cast<unsigned long long>(exact));
}

void contingencyGeometry() {
    Crossing nominal(true, 4, 1, avoidanceSettings, true, -.3, 6.7);
    nominal.begin();
    const auto clear = nominal.proposeWith(*nominal.leader->engagement(), 1);
    require(clear.command.has_value(), "the moving peer clears the crossing in time");

    Crossing alternate(true, 4, 1, avoidanceSettings, true, -.3, 6.7);
    alternate.begin();
    const auto* stop = alternate.prepareStop(.5);
    const auto blocked =
        alternate.proposeWith(*alternate.leader->engagement(), 1, {}, false, true, stop);
    require(!blocked.command && !alternate.follower.host.snapshot().owner
                && blocked.update.report.problem.movement == MovementStatus::unsupported
                && blocked.update.report.problem.refusal == MovementRefusal::coverage,
            "a stopped peer in the crossing prevents admission even when nominal is clear");
}

void contingencyExecution() {
    for (const bool ground : {true, false}) {
        for (const unsigned requestAt : {3u, 5u}) {
            Crossing crossing(ground, 4, 1);
            crossing.begin();
            const auto* branch = crossing.prepareStop(.5);
            auto& follower = crossing.follower;
            const auto begin =
                crossing.proposeWith(*crossing.leader->engagement(), 1, {}, false, true, branch);
            require(begin.command.has_value(), "both branches admit a dependent phase");
            crossing.applyFollower(*begin.command);
            std::optional<MovementCommand> stop;
            Vec3 switchPosition{};
            double minimum = std::numeric_limits<double>::max();
            for (unsigned step = 0; step < 16; ++step) {
                if (step == requestAt) {
                    crossing.leader->requestInterruption();
                    auto proposed = crossing.leader->propose(crossing.host.snapshot(), .125);
                    require(proposed.command
                                && proposed.command->kind() == MovementCommandKind::interrupt,
                            "the existing owner issues interruption");
                    stop = std::move(proposed.command);
                    const auto receipt = crossing.host.submit(*stop, crossing.actual);
                    require(receipt.status == ExecutionReceiptStatus::unknown,
                            "interrupt remains pending");
                    crossing.leader->acknowledge(receipt);
                }
                const auto b = follower.propose();
                require(b.command.has_value(), "dependent physical advance");
                if (stop)
                    crossing.host.safetyTick(.125, crossing.actual);
                else {
                    const auto a = crossing.leader->propose(crossing.host.snapshot(), .125);
                    require(a.command.has_value(), "nominal physical advance");
                    crossing.applyLeader(*a.command);
                }
                const auto a = crossing.host.snapshot();
                if (a.time == .5) {
                    require(a.state.velocity.length() > 0, "brake starts at nonzero speed");
                    switchPosition = a.state.position;
                }
                if (a.time > .5 && requestAt == 3) {
                    const auto bounds = branch->bounds(a.time, a.time, crossing.actual);
                    require(bounds.bounds
                                && bounds.bounds->classify(a.state.position)
                                       != PointRelation::outside
                                && a.state.position != switchPosition && a.state.velocity == Vec3{},
                            "actual brake moves the body then holds inside the proven branch");
                }
                crossing.applyFollower(*b.command);
                const auto observed = follower.host.snapshot();
                require(a.time == observed.time, "branch and dependent share the physical clock");
                minimum = std::min(minimum, (a.state.position - observed.state.position).length());
            }
            require(follower.report().phase == ExecutionPhase::completed && minimum > .65,
                    "dependent completes with observed separation");
            if (requestAt == 5)
                require(crossing.host.snapshot().state.velocity.length() > 0,
                        "a request after the boundary preserves the nominal trajectory");
            for (unsigned i = 0; i < 8 && crossing.host.stopping(); ++i)
                crossing.host.safetyTick(.125, crossing.actual);
            const auto applied =
                crossing.host.reconcile(stop->execution(), stop->sequence(), crossing.actual);
            require(applied.status == ExecutionReceiptStatus::applied,
                    "host settles the original interruption after retirement");
            crossing.leader->acknowledge(applied);
            require(crossing.leader->report().phase == ExecutionPhase::interrupted,
                    "original owner reconciles the brake");
        }
    }
}

void contingencyBinding() {
    Crossing shortBranch(true, 4, 1);
    shortBranch.begin();
    const auto* shortStop = shortBranch.prepareStop(.5, 1.5);
    const auto incomplete =
        shortBranch.proposeWith(*shortBranch.leader->engagement(), 1, {}, false, true, shortStop);
    require(!incomplete.command
                && incomplete.update.report.problem.movement == MovementStatus::unsupported
                && incomplete.update.report.problem.refusal == MovementRefusal::duration,
            "a branch must cover the complete dependent phase");

    Crossing changed(true, 4, 1);
    changed.begin();
    const auto* original = changed.prepareStop(.5);
    const auto proposal =
        changed.proposeWith(*changed.leader->engagement(), 1, {}, false, true, original);
    require(proposal.command.has_value(), "initial proposal binds the prepared branch revision");
    changed.prepareStop(.5, 2, {85, 2});
    const auto before = changed.follower.host.snapshot();
    const auto refused = changed.follower.host.submit(*proposal.command, changed.follower.actual);
    require(refused.status == ExecutionReceiptStatus::declined
                && refused.problem.movement == MovementStatus::stale
                && changed.follower.host.snapshot().version == before.version
                && !changed.follower.host.snapshot().owner,
            "replacing the prepared branch after proof invalidates the permit before effect");
}

class ExhaustingStop final : public MovementContingency {
public:
    explicit ExhaustingStop(const ForceStop& branch) : branch_(branch) {}
    const MovementContingencyDescription& description() const noexcept override {
        return branch_.description();
    }
    MovementBoundsResult bounds(double begin, double end, WorkContext& context) const override {
        const auto result = branch_.bounds(begin, end, context);
        if (!context.work.consume(context.work.limit() - context.work.used())
            || !context.work.consume(1))
            return {MovementStatus::workLimit, {}};
        return result;
    }

private:
    const ForceStop& branch_;
};

void contingencyResources() {
    Crossing crossing(true, 4, 1);
    crossing.begin();
    const ExhaustingStop limited(*crossing.prepareStop(.5));
    const auto proposal =
        crossing.proposeWith(*crossing.leader->engagement(), 1, {}, false, true, &limited);
    require(!proposal.command && crossing.follower.planning.exhausted()
                && proposal.update.report.problem.movement == MovementStatus::workLimit
                && !crossing.follower.host.snapshot().owner,
            "contingency verification shares the execution credits without publishing effects");
}

struct StopPair {
    std::array<std::optional<ForceStop>, 2> storage;
    std::array<const ForceStop*, 2> branches;

    StopPair(Crossing& crossing,
             std::array<double, 2> offsets,
             std::array<double, 2> coverage = {2, 2}) {
        const auto engagement = crossing.leader->engagement();
        require(engagement.has_value(), "window needs the peer's applied receipt");
        for (std::size_t i = 0; i < branches.size(); ++i) {
            storage[i] = crossing.host.prepareStop(
                *engagement, {85, i + 1}, offsets[i], coverage[i], crossing.actual);
            require(storage[i].has_value(), "each selectable brake is physically prepared");
            branches[i] = &*storage[i];
        }
    }
    StopPair(const StopPair&) = delete;
    StopPair& operator=(const StopPair&) = delete;

    ForceStopWindow window(WorkBudget& work, SourceRevision revision = {86, 1}) const {
        const auto result = ForceStopWindow::build(revision, branches, work);
        require(result.has_value(), "ordered selectable boundaries");
        return *result;
    }
};

void runWindowCrossing(bool ground, unsigned requestAt, std::optional<std::size_t> chosen) {
    Crossing crossing(ground, 4, 1);
    crossing.begin();
    const StopPair stops(crossing, {.5, .75});
    const auto window = stops.window(crossing.leaderPhysics);
    crossing.coordination.windowPlan(window);
    auto& follower = crossing.follower;
    const auto begin =
        crossing.proposeWith(*crossing.leader->engagement(), 1, {}, false, true, nullptr, &window);
    require(begin.command.has_value(), "the same permit admits the full window");
    crossing.applyFollower(*begin.command);
    std::optional<MovementCommand> stop;
    double minimum = std::numeric_limits<double>::max();
    const auto* branch = chosen ? stops.branches[*chosen] : nullptr;
    for (unsigned tick = 0; tick < 16; ++tick) {
        if (tick == requestAt) {
            crossing.leader->requestInterruption();
            stop = crossing.leader->propose(crossing.host.snapshot(), .125).command;
            require(stop.has_value(), "original owner proposes interruption");
            const auto receipt = crossing.host.submit(*stop, crossing.actual);
            require(receipt.status == ExecutionReceiptStatus::unknown, "protected stop is pending");
            crossing.leader->acknowledge(receipt);
        }
        const auto b = follower.propose();
        require(b.command.has_value(), "the dependent continues under its permit");
        if (stop)
            crossing.host.safetyTick(.125, crossing.actual);
        else {
            const auto a = crossing.leader->propose(crossing.host.snapshot(), .125);
            require(a.command.has_value(), "the peer follows its nominal prefix");
            crossing.applyLeader(*a.command);
        }
        const auto observed = crossing.host.snapshot();
        if (stop)
            require(
                crossing.host.reconcile(stop->execution(), stop->sequence(), crossing.actual).status
                    == ExecutionReceiptStatus::unknown,
                "braking and holding leave the original receipt pending until release");
        if (branch && observed.time > branch->description().switchOffset) {
            const auto bounds = branch->bounds(observed.time, observed.time, crossing.actual);
            require(
                bounds.bounds
                    && bounds.bounds->classify(observed.state.position) != PointRelation::outside
                    && observed.state.velocity == Vec3{},
                "the selected profile brakes and keeps the same held pose after later boundaries");
        }
        crossing.applyFollower(*b.command);
        require(observed.time == follower.host.snapshot().time,
                "the two physical clocks stay synchronized");
        minimum = std::min(
            minimum, (observed.state.position - follower.host.snapshot().state.position).length());
    }
    require(follower.report().phase == ExecutionPhase::completed && minimum > .65
                && (crossing.host.snapshot().state.velocity == Vec3{}) == chosen.has_value(),
            "the dependent is released at its endpoint and the late case stays nominal");
    require(stop.has_value(), "the original interruption is still tracked");
    for (unsigned i = 0; i < 8 && crossing.host.stopping(); ++i)
        crossing.host.safetyTick(.125, crossing.actual);
    const auto receipt =
        crossing.host.reconcile(stop->execution(), stop->sequence(), crossing.actual);
    require(receipt.status == ExecutionReceiptStatus::applied,
            "the same stop settles after release");
    crossing.leader->acknowledge(receipt);
    require(crossing.leader->report().phase == ExecutionPhase::interrupted,
            "the original owner confirms physical rest");
}

void contingencyWindowExecution() {
    for (const bool ground : {true, false}) {
        runWindowCrossing(ground, 3, 0);
        runWindowCrossing(ground, 5, 1);
    }
}

void contingencyWindowLate() {
    for (const bool ground : {true, false})
        runWindowCrossing(ground, 7, {});
}

void contingencyWindowConflict() {
    Crossing control(true, 4, 1, avoidanceSettings, true, -.7, 9);
    control.begin();
    const auto* first = control.prepareStop(.125);
    const auto clear =
        control.proposeWith(*control.leader->engagement(), 1, {}, false, true, first);
    require(clear.command.has_value(),
            "the earlier stop and nominal phase both clear the crossing");

    Crossing crossing(true, 4, 1, avoidanceSettings, true, -.7, 9);
    crossing.begin();
    const StopPair stops(crossing, {.125, .625});
    const auto window = stops.window(crossing.leaderPhysics);
    const auto refused =
        crossing.proposeWith(*crossing.leader->engagement(), 1, {}, false, true, nullptr, &window);
    require(!refused.command && !crossing.follower.host.snapshot().owner
                && refused.update.report.problem.movement == MovementStatus::unsupported
                && refused.update.report.problem.refusal == MovementRefusal::coverage,
            "a conflict confined to the later stop rejects the entire advertised window");
}

void contingencyWindowBinding() {
    Crossing crossing(true, 4, 1);
    crossing.begin();
    const StopPair stops(crossing, {.5, .75});
    const auto window = stops.window(crossing.leaderPhysics);
    const std::array reversed{stops.branches[1], stops.branches[0]};
    const std::array duplicate{stops.branches[0], stops.branches[0]};
    require(!ForceStopWindow::build({86, 2}, reversed, crossing.leaderPhysics)
                && !ForceStopWindow::build({86, 2}, duplicate, crossing.leaderPhysics),
            "unsorted and duplicate clock boundaries are refused");
    crossing.coordination.windowPlan(window);
    const auto begin =
        crossing.proposeWith(*crossing.leader->engagement(), 1, {}, false, true, nullptr, &window);
    require(begin.command.has_value(), "the proposal binds the window identity");
    crossing.coordination.windowPlan(stops.window(crossing.leaderPhysics, {86, 2}));
    const auto before = crossing.follower.host.snapshot();
    const auto refused = crossing.follower.host.submit(*begin.command, crossing.follower.actual);
    require(refused.status == ExecutionReceiptStatus::declined
                && refused.problem.movement == MovementStatus::stale
                && crossing.follower.host.snapshot().version == before.version
                && !crossing.follower.host.snapshot().owner,
            "replacing the window after proof refuses before effect");

    Crossing uncovered(true, 4, 1);
    uncovered.begin();
    const StopPair shortStops(uncovered, {.5, .75}, {2, 1.5});
    const auto shortWindow = shortStops.window(uncovered.leaderPhysics);
    const auto missing = uncovered.proposeWith(
        *uncovered.leader->engagement(), 1, {}, false, true, nullptr, &shortWindow);
    require(!missing.command
                && missing.update.report.problem.movement == MovementStatus::unsupported
                && missing.update.report.problem.refusal == MovementRefusal::duration,
            "every selectable branch must cover the whole dependent phase");
}

void contingencyWindowResources() {
    Crossing crossing(true, 4, 1);
    crossing.begin();
    const StopPair stops(crossing, {.5, .75});
    WorkBudget shortBuild(1);
    require(!ForceStopWindow::build({86, 1}, stops.branches, shortBuild) && shortBuild.exhausted(),
            "building a window charges each inspected branch");
    const auto window = stops.window(crossing.leaderPhysics);
    WorkBudget shortLookup(0);
    require(!window.select(.625, {}, shortLookup) && shortLookup.exhausted(),
            "a lookup cannot choose an unchecked branch when out of credits");
    WorkBudget lookup(2);
    require(window.select(.625, {}, lookup) == stops.branches[1] && lookup.used() <= 2,
            "a charged lookup chooses the next admissible clock");

    class LimitedWindow final : public MovementContingencyWindow {
    public:
        explicit LimitedWindow(const StopPair& stops)
            : first_(*stops.branches[0]), last_(*stops.branches[1]) {}
        SourceRevision revision() const noexcept override {
            return {86, 1};
        }
        std::size_t size() const noexcept override {
            return 2;
        }
        const MovementContingency& branch(std::size_t index) const noexcept override {
            if (index == 0)
                return first_;
            return last_;
        }

    private:
        const ForceStop& first_;
        ExhaustingStop last_;
    };
    const LimitedWindow limited(stops);
    const auto proposal =
        crossing.proposeWith(*crossing.leader->engagement(), 1, {}, false, true, nullptr, &limited);
    require(!proposal.command && crossing.follower.planning.exhausted()
                && proposal.update.report.problem.movement == MovementStatus::workLimit
                && !crossing.follower.host.snapshot().owner,
            "work exhaustion on the later branch refuses the dependent before publication");
}

// Physical corridor shared by the support and free-space cases. The ceiling
// and wall spacing prevent an unnoticed second lane or vertical bypass.
SceneWorld corridorWorld(MovementBody body, bool ground, bool refuge) {
    const double level = ground ? 0. : 2.;
    SceneWorld world(
        BoxBodyWorld{body, {50, 1}, ground ? Vec3{0, -10, 0} : Vec3{}, {.1, .1, .1}, ground, 0, 20},
        ground ? std::vector<Platform>{{-3, 3, -.5, 1.5}} : std::vector<Platform>{});
    world.domain = Aabb::fromCorners({-2.5, level - .16, -.4}, {2.5, level + .16, 1.1});
    const auto wall = [&](double first, double last, double near, double far) {
        world.physics.obstacles.push_back(
            *Aabb::fromCorners({first, level - .3, near}, {last, level + .3, far}));
    };
    wall(-3, 3, -.5, -.16);
    if (refuge) {
        wall(-3, -.35, .16, 1.5);
        wall(.35, 3, .16, 1.5);
    } else
        wall(-3, 3, .16, 1.5);
    return world;
}

MovementState corridorState(bool ground, double x, double z = 0) {
    return {
        {x, ground ? 0. : 2., z}, {}, ground ? std::optional(MovementSupport{1}) : std::nullopt, 0};
}

struct CorridorActor {
    SceneWorld world;
    ForceHost host;
    CorridorActor(
        MovementBody body, bool ground, bool refuge, double start, ForceCoordination& coordination)
        : world(corridorWorld(body, ground, refuge)),
          host(world,
               world,
               body,
               corridorState(ground, start),
               {2,
                1000,
                20,
                20,
                1e-7,
                1e-7,
                1e-7,
                65536,
                ground ? ForceConstraint::support : ForceConstraint::freeSpace,
                1e-7},
               &coordination) {}
};

struct CorridorReplaySlot {
    CoordinationReplay& calendar;
    std::size_t movingMember;
    bool delayReceipt{};
    SourceRevision* reviseWhilePending{};
};

struct Corridor {
    PairCoordination coordination;
    Memory memory;
    WorkBudget work{credits};
    WorkContext actual{work, memory};
    CorridorActor left, right;
    std::array<std::shared_ptr<const MovementModel>, 1> models;
    std::shared_ptr<const SteeringRegistry> steering = std::make_shared<SteeringRegistry>();
    std::uint64_t nextExecution{}, nextPopulation{};
    double minimumGap = std::numeric_limits<double>::max();
    static constexpr double duration = 2, tick = .125;
    static constexpr unsigned ticks = static_cast<unsigned>(duration / tick);
    static inline const MovementChecks checks{65536, 1e-7, 1e-7};
    static inline const MovementExecutionSettings executionSettings{1e-6, 1e-6, 1e-6, tick, 65536};

    Corridor(bool ground, bool refuge)
        : left({1}, ground, refuge, -2, coordination), right({2}, ground, refuge, 2, coordination),
          models{Chain(ground).model} {}

    std::unique_ptr<MovementExecution>
    nominate(CorridorActor& actor,
             MovementState goal,
             bool useFollowing,
             PathAvoidanceSettings avoidance = avoidanceSettings) {
        const auto before = actor.host.snapshot();
        const SourceRevision execution{88, ++nextExecution};
        if (!useFollowing) {
            const auto prepared = prepareMovement(*models[0],
                                                  {before.state, goal, before.body, duration},
                                                  actor.world,
                                                  checks,
                                                  work,
                                                  memory);
            require(prepared.candidate.has_value(), "corridor holder has a physically valid phase");
            return std::make_unique<MovementExecution>(models[0],
                                                       *prepared.candidate,
                                                       actor.world,
                                                       executionSettings,
                                                       execution,
                                                       work,
                                                       memory);
        }
        const std::array phases{MovementPhase{models[0], {}, duration, goal}};
        auto prepared = MovementSequenceBuilder()
                            .phases(phases)
                            .checks(checks)
                            .limits({1, 65536, 65536})
                            .prepare({before.state, goal, before.body},
                                     actor.world,
                                     nullptr,
                                     {89, nextExecution},
                                     work,
                                     memory);
        require(prepared.sequence != nullptr, "corridor follower phase clears static geometry");
        auto options = settings();
        options.following->selection.avoidance = avoidance;
        const auto policy =
            PathFollowingBuilder()
                .steering(steering, *options.steering)
                .settings(options.following->selection)
                .permissions({{90, 1}, prepared.sequence->revision(), models, {}})
                .weights(weights)
                .checks(checks)
                .build(*prepared.sequence, actor.world, {91, nextExecution}, 65536, work, memory);
        require(policy.policy != nullptr, "corridor builds the shared following policy");
        return std::make_unique<MovementExecution>(std::move(prepared.sequence),
                                                   actor.world,
                                                   nullptr,
                                                   executionSettings,
                                                   checks,
                                                   execution,
                                                   work,
                                                   memory,
                                                   policy.policy);
    }

    void
    apply(CorridorActor& actor, MovementExecution& execution, const ExecutionProposal& proposal) {
        require(proposal.command.has_value(), "corridor command available");
        const auto receipt = actor.host.submit(*proposal.command, actual);
        require(receipt.status == ExecutionReceiptStatus::applied,
                "corridor command physically applied");
        execution.acknowledge(receipt);
    }

    void beginPeer(CorridorActor& actor, MovementExecution& execution) {
        coordination.bind(actor.host, execution);
        apply(actor, execution, execution.propose(actor.host.snapshot(), tick));
        require(execution.engagement().has_value(), "peer phase is backed by the applied receipt");
    }

    ExecutionProposal propose(CorridorActor& actor,
                              MovementExecution& execution,
                              const MovementEngagement& hold,
                              bool committed = true) {
        const auto before = actor.host.snapshot();
        const auto neighbors = population(before,
                                          work,
                                          memory,
                                          ++nextPopulation,
                                          {},
                                          duration,
                                          crowdFrame,
                                          hold.observation(),
                                          5);
        if (!committed) {
            const AvoidancePhaseInput input{neighbors, 0};
            return execution.propose(before, tick, &input);
        }
        const std::array entries{AvoidanceCommitment{1, hold, 1e-6}};
        const auto& permit =
            coordination.offer(before, hold, neighbors.source()->description().revision, {});
        const AvoidancePhaseInput input{neighbors, 0, entries, &permit};
        return execution.propose(before, tick, &input);
    }

    // One holder and one follower per slot. Both release on their observed
    // endpoints before the pilot can select the next pair of roles.
    void leg(CorridorActor& mover,
             CorridorActor& waiter,
             MovementState target,
             bool compareIndependent = false,
             std::optional<CorridorReplaySlot> replay = {}) {
        const auto waitState = waiter.host.snapshot().state;
        auto moving = nominate(mover, target, true);
        auto waiting = nominate(waiter, waitState, false);
        const auto slot = replay ? replay->calendar.nextSlot() : 0;
        std::array<const MovementExecution*, 2> authorities{};
        if (replay) {
            authorities[replay->movingMember] = moving.get();
            authorities[1 - replay->movingMember] = waiting.get();
            std::array<CoordinationReplayInput, 2> members;
            members[replay->movingMember] = {moving.get(), mover.host.snapshot()};
            members[1 - replay->movingMember] = {waiting.get(), waiter.host.snapshot()};
            std::array<std::uint64_t, 2> progress;
            require(replay->calendar.open(members, progress, work)
                        == CoordinationReplayStatus::ready,
                    "calendar binds the current synchronized physical frontier");
            coordination.bind(waiter.host, *waiting);
            const auto begin = waiting->propose(waiter.host.snapshot(), tick);
            require(begin.command
                        && replay->calendar.approve(
                               1 - replay->movingMember, *waiting, waiter.host.snapshot(), work)
                               == CoordinationReplayStatus::ready,
                    "calendar approves the actual hold before publication");
            apply(waiter, *waiting, begin);
        } else {
            beginPeer(waiter, *waiting);
        }
        const auto hold = waiting->engagement();
        require(hold.has_value(), "peer phase is backed by the applied receipt");
        if (compareIndependent) {
            auto independent = nominate(mover, target, true);
            const auto refused = propose(mover, *independent, *hold, false);
            require(!refused.command && !mover.host.snapshot().owner
                        && refused.update.report.problem.refusal == MovementRefusal::coverage,
                    "a merely observed waiter does not authorize the same confined pass");
        }
        const auto begin = propose(mover, *moving, *hold);
        if (replay)
            require(begin.command
                        && replay->calendar.approve(
                               replay->movingMember, *moving, mover.host.snapshot(), work)
                               == CoordinationReplayStatus::ready,
                    "calendar approves the prepared moving command before publication");
        apply(mover, *moving, begin);
        for (unsigned step = 0; step < ticks; ++step) {
            const auto a = waiting->propose(waiter.host.snapshot(), tick);
            const auto b = moving->propose(mover.host.snapshot(), tick);
            apply(waiter, *waiting, a);
            if (replay && replay->delayReceipt && step + 1 == ticks) {
                require(b.command && b.command->final(), "terminal command to reconcile");
                const auto applied = mover.host.submit(*b.command, actual);
                require(applied.status == ExecutionReceiptStatus::applied && applied.coordination,
                        "host applied one terminal effect under the existing permit");
                auto unresolved = applied;
                unresolved.status = ExecutionReceiptStatus::unknown;
                unresolved.observation.reset();
                moving->acknowledge(unresolved);
                if (replay->reviseWhilePending)
                    ++replay->reviseWhilePending->revision;
                require(replay->calendar.settle(authorities, work)
                                == CoordinationReplayStatus::awaitingReceipt
                            && replay->calendar.nextSlot() == slot
                            && !moving->propose(mover.host.snapshot(), tick).command,
                        "unknown terminal effect cannot advance the calendar");
                auto wrong = applied;
                wrong.coordination.reset();
                moving->acknowledge(wrong);
                require(replay->calendar.settle(authorities, work)
                            == CoordinationReplayStatus::awaitingReceipt,
                        "receipt without the original permit does not settle the calendar");
                const auto effects = mover.host.appliedCommands;
                const auto settled =
                    mover.host.reconcile(b.command->execution(), b.command->sequence(), actual);
                require(settled.status == ExecutionReceiptStatus::applied
                            && settled.coordination == applied.coordination
                            && mover.host.appliedCommands == effects,
                        "reconciliation reads the original effect without replaying it");
                moving->acknowledge(settled);
            } else {
                apply(mover, *moving, b);
            }
            const auto held = waiter.host.snapshot(), moved = mover.host.snapshot();
            require(held.time == moved.time && held.state == waitState,
                    "the declared hold stays stationary on the physical clock");
            minimumGap =
                std::min(minimumGap, (held.state.position - moved.state.position).length());
        }
        require(mover.host.snapshot().state == target && !mover.host.snapshot().owner
                    && !waiter.host.snapshot().owner
                    && waiting->report().phase == ExecutionPhase::completed
                    && moving->report().phase == ExecutionPhase::completed,
                "both terminal receipts precede role changes");
        if (replay) {
            const auto settled = replay->calendar.settle(authorities, work);
            require((settled == CoordinationReplayStatus::ready
                     || settled == CoordinationReplayStatus::completed)
                        && replay->calendar.nextSlot() == slot + 1,
                    "the calendar advances once after both observed boundaries are settled");
        }
    }
};

void corridorPass(bool reportMetrics = true) {
    for (const bool ground : {true, false}) {
        Corridor corridor(ground, true);
        auto& a = corridor.left;
        auto& b = corridor.right;
        const auto west = a.host.snapshot().state, east = b.host.snapshot().state;
        const auto junction = corridorState(ground, 0);
        const auto refuge = corridorState(ground, 0, .75);
        corridor.leg(a, b, junction);
        corridor.leg(a, b, refuge);
        corridor.leg(b, a, west, true);
        corridor.leg(a, b, junction);
        corridor.leg(a, b, east);
        require(a.host.snapshot().state == east && b.host.snapshot().state == west
                    && a.host.snapshot().time == 10 && b.host.snapshot().time == 10
                    && corridor.minimumGap > .7 && corridor.memory.tracked.live == 0,
                "the two bodies exchange ends in the walled scene and retire tracked storage");
        if (reportMetrics)
            std::printf("corridor %s gap=%.6f ticks=%llu work=%llu tracked_peak=%zu\n",
                        ground ? "support" : "volume",
                        corridor.minimumGap,
                        static_cast<unsigned long long>(a.host.physicsSteps + b.host.physicsSteps),
                        static_cast<unsigned long long>(corridor.work.used()),
                        corridor.memory.tracked.peak);
    }
}

struct SlotTrajectory final : MovementTrajectory {
    const MovementModel& model;
    const MovementCandidate& candidate;
    WorkContext& context;

    SlotTrajectory(const MovementModel& model,
                   const MovementCandidate& candidate,
                   WorkContext& context)
        : model(model), candidate(candidate), context(context) {}
    double duration() const noexcept override {
        return candidate.request().duration;
    }
    MovementSampleResult sample(double time) override {
        return model.sample(candidate, time, context);
    }
    MovementBoundsResult bounds(double begin, double end) override {
        return model.bounds(candidate, begin, end, context);
    }
};

using SlotStatus = SearchSourceStatus;

CoordinationSlotCheck slotResult(MovementStatus status) {
    switch (status) {
        case MovementStatus::ready:
            return {SlotStatus::ready, true};
        case MovementStatus::refused:
            return {SlotStatus::ready, false};
        case MovementStatus::workLimit:
            return {SlotStatus::workLimit, false};
        case MovementStatus::memoryLimit:
            return {SlotStatus::memoryLimit, false};
        case MovementStatus::phaseLimit:
            return {SlotStatus::stateLimit, false};
        case MovementStatus::allocationFailure:
            return {SlotStatus::allocationFailure, false};
        case MovementStatus::callbackFailure:
            return {SlotStatus::callbackFailure, false};
        case MovementStatus::numericRange:
            return {SlotStatus::numericRange, false};
        case MovementStatus::missingData:
            return {SlotStatus::missingData, false};
        case MovementStatus::stale:
            return {SlotStatus::stale, false};
        case MovementStatus::unsupported:
            return {SlotStatus::unsupported, false};
        default:
            return {SlotStatus::invalid, false};
    }
}

struct CorridorScheduleWorld final : CoordinationScheduleWorld {
    Corridor& corridor;
    std::array<MovementState, 5> refugeRoute;
    std::array<MovementState, 2> straightRoute;
    std::size_t refugeMember;
    std::optional<Vec3> external;
    SourceRevision version{92, 1};
    std::uint64_t checks{}, snapshot{};

    CorridorScheduleWorld(Corridor& corridor, bool ground, std::size_t refugeMember)
        : corridor(corridor), refugeRoute{corridorState(ground, refugeMember == 0 ? -2 : 2),
                                          corridorState(ground, 0),
                                          corridorState(ground, 0, .75),
                                          corridorState(ground, 0),
                                          corridorState(ground, refugeMember == 0 ? 2 : -2)},
          straightRoute{refugeRoute.back(), refugeRoute.front()}, refugeMember(refugeMember) {}

    SourceRevision revision() const noexcept override {
        return version;
    }
    SlotStatus exhaustionStatus() const noexcept override {
        return SlotStatus::ready;
    }
    std::span<const MovementState> route(std::size_t member) const noexcept {
        return member == refugeMember ? std::span<const MovementState>(refugeRoute)
                                      : std::span<const MovementState>(straightRoute);
    }
    CoordinationSlotCheck check(const CoordinationSlot& slot, WorkContext& context) override {
        ++checks;
        std::array actors{&corridor.left, &corridor.right};
        std::array<MovementObservation, 2> before;
        std::array<std::optional<MovementCandidate>, 2> candidates;
        const auto& model = *corridor.models[0];
        const auto duration = slot.end - slot.begin;
        for (std::size_t member = 0; member < actors.size(); ++member) {
            const auto path = route(member);
            const auto progress = slot.progress[member];
            before[member] = actors[member]->host.snapshot();
            before[member].state = path[progress];
            before[member].time = slot.begin;
            const auto target = path[progress + (slot.moves(member) ? 1 : 0)];
            auto checked =
                prepareMovement(model,
                                {before[member].state, target, before[member].body, duration},
                                actors[member]->world,
                                Corridor::checks,
                                context.work,
                                context.memory);
            if (checked.status != MovementStatus::ready)
                return slotResult(checked.status);
            candidates[member] = std::move(checked.candidate);
        }
        const auto envelope = [](Vec3 position) {
            constexpr Vec3 half{.1, .1, .1};
            return *Aabb::fromCorners(position - half, position + half);
        };
        std::array<NeighborObservation, 3> observations{
            NeighborObservation{before[0],
                                envelope(before[0].state.position),
                                NeighborKnowledge::linearVelocity,
                                {}},
            NeighborObservation{before[1],
                                envelope(before[1].state.position),
                                NeighborKnowledge::linearVelocity,
                                {}},
            NeighborObservation{
                {{3}, before[0].source, 1, slot.begin, {external.value_or(Vec3{}), {}, {}, 0}, {}},
                envelope(external.value_or(Vec3{})),
                NeighborKnowledge::positionOnly,
                {}}};
        const std::size_t count = external ? 3 : 2;
        const auto neighbors = NeighborPopulationBuilder()
                                   .observations(std::span(observations).first(count))
                                   .build({{81, ++snapshot},
                                           crowdFrame,
                                           slot.begin,
                                           slot.begin,
                                           Aabb::fromCorners({-30, -30, -30}, {30, 30, 30})},
                                          {count, 2, 65536},
                                          context.work,
                                          context.memory);
        if (neighbors.status != NeighborStatus::ready)
            return {neighbors.status == NeighborStatus::workLimit     ? SlotStatus::workLimit
                    : neighbors.status == NeighborStatus::memoryLimit ? SlotStatus::memoryLimit
                    : neighbors.status == NeighborStatus::allocationFailure
                        ? SlotStatus::allocationFailure
                        : SlotStatus::invalid,
                    false};
        const auto population =
            AvoidancePopulation::prepare(neighbors.source,
                                         {duration, .25, .25, .04, {0, 1, 0}, 1e-10, 1e-5, 1e-9},
                                         context.work);
        if (population.status == NeighborStatus::workLimit)
            return {SlotStatus::workLimit, false};
        if (!population.population)
            return {SlotStatus::invalid, false};
        SlotTrajectory first(model, *candidates[0], context),
            second(model, *candidates[1], context);
        const std::array phases{CoordinatedPhase{0, before[0], *candidates[0], first, 1e-6},
                                CoordinatedPhase{1, before[1], *candidates[1], second, 1e-6}};
        const auto checked =
            verifyCoordinatedPhases(*population.population, phases, {2, 2, 65536, 12}, context);
        // These bounded paths and .25 speed envelopes fit inside the complete
        // [-30,30] snapshot. A coverage refusal here is an uncertified separation
        // under the fixture's conservative verifier, not an unknown population.
        if (checked.status == MovementStatus::unsupported
            && checked.refusal == MovementRefusal::coverage)
            return {SlotStatus::ready, false};
        return slotResult(checked.status);
    }
};

SearchReport chooseSlots(CoordinationSchedule& source,
                         std::string_view algorithm,
                         WorkBudget& work,
                         std::pmr::memory_resource& memory,
                         std::span<SearchPathStep> path,
                         SearchLimits grant = {512, 4096, 1 << 20}) {
    SearchRegistry registry;
    auto search = registry.create(algorithm, source, {0}, work, grant, memory);
    require(search.query != nullptr, "use the common static query for coordination");
    const auto report = search.query->advance(512);
    if (report.status == SearchStatus::found)
        require(search.query->copyPath(path) == SearchCopyStatus::copied,
                "copy one complete schedule");
    return report;
}

SearchReport chooseSlots(CoordinationScheduleWorld& world,
                         std::span<const std::uint64_t> legs,
                         std::uint64_t horizon,
                         std::string_view algorithm,
                         WorkBudget& work,
                         std::pmr::memory_resource& memory,
                         std::span<SearchPathStep> path,
                         SearchLimits grant = {512, 4096, 1 << 20}) {
    auto source = CoordinationSchedule::build(
        world, legs, {0, Corridor::duration, 0, 8, horizon}, {93, 1}, work);
    require(source.schedule.has_value(), "schedule inputs valid under the supplied bounds");
    return chooseSlots(*source.schedule, algorithm, work, memory, path, grant);
}

struct SelectedCorridor {
    Corridor corridor;
    CorridorScheduleWorld world;
    std::array<std::uint64_t, 2> legs;
    std::array<SearchPathStep, 7> path;
    rgn_tests::TrackingResource memory;
    CoordinationScheduleBuild source;
    SearchReport report;
    std::array<SourceRevision, 5> modelVersions;
    std::array<CoordinationReplayRoute, 2> routes;
    std::array<CoordinationReplayMember, 2> storage;

    SelectedCorridor(bool ground, std::size_t refuge)
        : corridor(ground, true), world(corridor, ground, refuge),
          legs{world.route(0).size() - 1, world.route(1).size() - 1},
          source(CoordinationSchedule::build(
              world, legs, {0, Corridor::duration, 0, 8, 6}, {93, 1}, corridor.work)),
          modelVersions([&] {
              std::array<SourceRevision, 5> revisions;
              revisions.fill(corridor.models[0]->revision());
              return revisions;
          }()),
          routes{CoordinationReplayRoute{{1},
                                         world.route(0),
                                         std::span(modelVersions).first(legs[0]),
                                         std::span(modelVersions).first(legs[0] + 1)},
                 CoordinationReplayRoute{{2},
                                         world.route(1),
                                         std::span(modelVersions).first(legs[1]),
                                         std::span(modelVersions).first(legs[1] + 1)}} {
        require(source.schedule.has_value(), "bounded corridor schedule source");
        report = chooseSlots(*source.schedule,
                             refuge == 0 ? searchAlgorithms::aStar : searchAlgorithms::dijkstra,
                             corridor.work,
                             memory,
                             path);
        require(report.status == SearchStatus::found && report.pathSize == 6 && report.cost == 5
                    && memory.live == 0 && corridor.left.host.physicsSteps == 0
                    && corridor.right.host.physicsSteps == 0,
                "five selected slots have no effects before physical admission");
    }
    std::span<const SearchPathStep> selected() const noexcept {
        return std::span<const SearchPathStep>(path).first(report.pathSize);
    }
    CoordinationReplay calendar() {
        return {*source.schedule, report, selected(), routes, storage};
    }
};

void scheduledCorridor() {
    for (const bool ground : {true, false}) {
        for (const auto refuge : {std::size_t{0}, std::size_t{1}}) {
            SelectedCorridor selected(ground, refuge);
            auto& corridor = selected.corridor;
            auto calendar = selected.calendar();
            const auto planningWork = corridor.work.used();
            std::array<std::size_t, 2> progress{};
            std::array actors{&corridor.left, &corridor.right};
            for (std::size_t slot = 1; slot < selected.report.pathSize; ++slot) {
                const auto action = selected.path[slot].action;
                require(action && action->value >= 1 && action->value <= actors.size(),
                        "a minimum schedule has one selected mover and one physical hold");
                const auto member = action->value - 1;
                corridor.leg(*actors[member],
                             *actors[1 - member],
                             selected.world.route(member)[++progress[member]],
                             false,
                             CorridorReplaySlot{calendar, member});
            }
            require(corridor.left.host.snapshot().state == corridorState(ground, 2)
                        && corridor.right.host.snapshot().state == corridorState(ground, -2)
                        && corridor.left.host.snapshot().time == 10
                        && corridor.right.host.snapshot().time == 10 && corridor.minimumGap > .7
                        && corridor.memory.tracked.live == 0 && calendar.nextSlot() == 5,
                    "fresh existing permits execute the selected exchange to observed arrival");
            std::printf(
                "schedule-corridor domain=%s refuge=%zu slots=%zu checks=%llu work=%llu peak=%zu\n",
                ground ? "ground" : "volume",
                refuge,
                selected.report.pathSize - 1,
                static_cast<unsigned long long>(selected.world.checks),
                static_cast<unsigned long long>(planningWork),
                selected.memory.peak);
        }
    }
}

void scheduleReplayStale() {
    for (const bool afterOpen : {false, true}) {
        SelectedCorridor selected(true, 0);
        auto calendar = selected.calendar();
        auto& corridor = selected.corridor;
        auto mover = corridor.nominate(corridor.left, selected.world.route(0)[1], false);
        const auto hold = corridor.right.host.snapshot();
        auto waiter = corridor.nominate(corridor.right, hold.state, false);
        const std::array members{
            CoordinationReplayInput{mover.get(), corridor.left.host.snapshot()},
            CoordinationReplayInput{waiter.get(), hold}};
        std::array<std::uint64_t, 2> progress;
        if (afterOpen) {
            require(calendar.open(members, progress, corridor.work)
                            == CoordinationReplayStatus::ready
                        && waiter->propose(hold, Corridor::tick).command,
                    "open a current slot and prepare its first command without effect");
        }
        ++selected.world.version.revision;
        const auto status = afterOpen ? calendar.approve(1, *waiter, hold, corridor.work)
                                      : calendar.open(members, progress, corridor.work);
        require(status == CoordinationReplayStatus::stale && calendar.nextSlot() == 0
                    && corridor.left.host.appliedCommands == 0
                    && corridor.right.host.appliedCommands == 0
                    && !corridor.left.host.snapshot().owner
                    && !corridor.right.host.snapshot().owner,
                "world revision after copying or opening the slot prevents any publication");
    }
}

void scheduleReplayReceipts() {
    for (const bool revise : {false, true}) {
        SelectedCorridor selected(revise, 0);
        auto calendar = selected.calendar();
        auto& corridor = selected.corridor;
        corridor.leg(
            corridor.left,
            corridor.right,
            selected.world.route(0)[1],
            false,
            CorridorReplaySlot{calendar, 0, true, revise ? &selected.world.version : nullptr});
        require(calendar.nextSlot() == 1 && corridor.left.host.snapshot().time == 2
                    && corridor.right.host.snapshot().time == 2,
                "the applied receipt settles one observed slot even if the calendar became stale");
        auto mover = corridor.nominate(corridor.left, selected.world.route(0)[2], false);
        const auto hold = corridor.right.host.snapshot();
        auto waiter = corridor.nominate(corridor.right, hold.state, false);
        const std::array members{
            CoordinationReplayInput{mover.get(), corridor.left.host.snapshot()},
            CoordinationReplayInput{waiter.get(), hold}};
        std::array<std::uint64_t, 2> progress;
        const auto expected =
            revise ? CoordinationReplayStatus::stale : CoordinationReplayStatus::ready;
        require(calendar.open(members, progress, corridor.work) == expected
                    && corridor.left.host.physicsSteps == Corridor::ticks
                    && corridor.right.host.physicsSteps == Corridor::ticks,
                "only a current calendar can open the next slot after the receipt");
    }
}

void scheduleReplayBoundary() {
    SelectedCorridor selected(true, 0);
    auto calendar = selected.calendar();
    auto& corridor = selected.corridor;
    auto wrongMover = corridor.nominate(corridor.left, selected.world.route(0).back(), false);
    const auto hold = corridor.right.host.snapshot();
    const auto otherModel =
        MovementBuilder(demo::walking({20, 40, 20, 10}, {1, 1, 0})).build({97, 1}).model;
    require(bool(otherModel), "alternate physical model");
    const auto prepared = prepareMovement(*otherModel,
                                          {hold.state, hold.state, hold.body, Corridor::duration},
                                          corridor.right.world,
                                          Corridor::checks,
                                          corridor.work,
                                          corridor.memory);
    require(prepared.candidate.has_value(), "different model can realize identical endpoints");
    MovementExecution waiter(otherModel,
                             *prepared.candidate,
                             corridor.right.world,
                             Corridor::executionSettings,
                             {97, 2},
                             corridor.work,
                             corridor.memory);
    std::array members{CoordinationReplayInput{wrongMover.get(), corridor.left.host.snapshot()},
                       CoordinationReplayInput{&waiter, hold}};
    const std::array<const MovementExecution*, 2> authorities{wrongMover.get(), &waiter};
    std::array<std::uint64_t, 2> progress{99, 99};
    auto forged = selected.path;
    forged[1].action = SearchAction{2};
    const auto changed = selected.source.schedule->readSlot(
        selected.report,
        std::span<const SearchPathStep>(forged).first(selected.report.pathSize),
        0,
        progress,
        corridor.work);
    require(changed.status == SearchSourceStatus::invalid && !changed.slot
                && progress == std::array<std::uint64_t, 2>{99, 99},
            "a corrupted action cannot change the decoded output");
    require(calendar.open(members, std::span(progress).first(1), corridor.work)
                == CoordinationReplayStatus::stateLimit,
            "caller progress storage has an explicit bound");
    members[1].observation.time = 1;
    require(calendar.open(members, progress, corridor.work) == CoordinationReplayStatus::refused,
            "different observed clocks cannot open a shared slot");
    members[1].observation = hold;
    require(calendar.open(members, progress, corridor.work) == CoordinationReplayStatus::ready
                && calendar.settle(authorities, corridor.work)
                       == CoordinationReplayStatus::awaitingBoundary,
            "a fresh planned slot is not yet an observed arrival");
    const auto start = corridor.left.host.snapshot();
    require(wrongMover->propose(start, Corridor::tick).command
                && calendar.approve(0, *wrongMover, start, corridor.work)
                       == CoordinationReplayStatus::refused,
            "a valid physical command cannot publish a different selected endpoint");
    require(waiter.propose(hold, Corridor::tick).command.has_value(),
            "prepared alternate hold command");
    require(calendar.approve(1, waiter, hold, corridor.work) == CoordinationReplayStatus::refused,
            "same endpoints cannot substitute a different physical model for the hold");
    auto changedObservation = hold;
    ++changedObservation.version;
    require(calendar.approve(1, waiter, changedObservation, corridor.work)
                    == CoordinationReplayStatus::refused
                && calendar.settle(authorities, corridor.work)
                       == CoordinationReplayStatus::awaitingReceipt
                && calendar.nextSlot() == 0 && corridor.left.host.appliedCommands == 0
                && corridor.right.host.appliedCommands == 0,
            "replay cannot publish a changed observation or fabricate a receipt");
}

void scheduleReplayAuthority() {
    SelectedCorridor selected(true, 0);
    auto calendar = selected.calendar();
    auto& corridor = selected.corridor;
    auto mover = corridor.nominate(corridor.left, selected.world.route(0)[1], false);
    const auto hold = corridor.right.host.snapshot();
    const auto& model = corridor.models[0];
    const auto prepared = prepareMovement(*model,
                                          {hold.state, hold.state, hold.body, Corridor::duration},
                                          corridor.right.world,
                                          Corridor::checks,
                                          corridor.work,
                                          corridor.memory);
    require(prepared.candidate.has_value(), "prepare a hold for the same-slot replacement test");
    std::optional<MovementExecution> waiter;
    const auto admit = [&] {
        waiter.emplace(model,
                       *prepared.candidate,
                       corridor.right.world,
                       Corridor::executionSettings,
                       SourceRevision{97, 2},
                       corridor.work,
                       corridor.memory);
    };
    admit();
    const auto id = waiter->executionRevision();
    const auto address = reinterpret_cast<std::uintptr_t>(&*waiter);
    const std::array members{CoordinationReplayInput{mover.get(), corridor.left.host.snapshot()},
                             CoordinationReplayInput{&*waiter, hold}};
    std::array<std::uint64_t, 2> progress;
    require(calendar.open(members, progress, corridor.work) == CoordinationReplayStatus::ready,
            "record the first instance only");
    const std::array<const MovementExecution*, 2> missing{mover.get(), nullptr};
    require(calendar.settle(missing, corridor.work) == CoordinationReplayStatus::stale,
            "a missing authority cannot settle a slot");
    waiter.reset();
    admit();
    const std::array<const MovementExecution*, 2> replacement{mover.get(), &*waiter};
    require(
        reinterpret_cast<std::uintptr_t>(&*waiter) == address && waiter->executionRevision() == id
            && waiter->propose(hold, Corridor::tick).command
            && calendar.approve(1, *waiter, hold, corridor.work) == CoordinationReplayStatus::stale
            && calendar.settle(replacement, corridor.work) == CoordinationReplayStatus::stale
            && calendar.nextSlot() == 0 && corridor.right.host.appliedCommands == 0,
        "reusing the address and public revision never substitutes the enrolled authority");
}

void scheduleRefusals() {
    for (const bool external : {false, true}) {
        Corridor corridor(true, external);
        CorridorScheduleWorld world(corridor, true, 0);
        if (external)
            world.external = Vec3{0, 0, .75};
        constexpr std::array<std::uint64_t, 2> legs{4, 1};
        std::array<SearchPathStep, 7> path;
        rgn_tests::TrackingResource memory;
        const auto report =
            chooseSlots(world, legs, 6, searchAlgorithms::aStar, corridor.work, memory, path);
        require(report.status == SearchStatus::noPath && memory.live == 0
                    && corridor.left.host.physicsSteps == 0
                    && corridor.right.host.physicsSteps == 0,
                "closed refuge or a bounded non-cooperative actor admits no exchange");
    }
}

struct SlotOracle final : CoordinationScheduleWorld {
    SourceRevision version{92, 1};
    bool incomplete{}, reviseDuringCheck{};
    std::size_t checked{};

    SourceRevision revision() const noexcept override {
        return version;
    }
    SlotStatus exhaustionStatus() const noexcept override {
        return incomplete ? SlotStatus::missingData : SlotStatus::ready;
    }
    CoordinationSlotCheck check(const CoordinationSlot& slot, WorkContext&) override {
        ++checked;
        require(slot.begin == static_cast<double>(slot.index) * Corridor::duration
                    && slot.end - slot.begin == Corridor::duration && slot.progress.size() == 3,
                "oracle receives the canonical clock and member progress");
        if (reviseDuringCheck)
            ++version.revision;
        return {SlotStatus::ready, slot.holds() || slot.index > 0};
    }
};

void scheduleBounds() {
    SlotOracle oracle;
    constexpr std::array<std::uint64_t, 3> legs{1, 1, 1};
    std::array<SearchPathStep, 6> path;
    rgn_tests::TrackingResource memory;
    WorkBudget work(credits);
    auto report = chooseSlots(oracle, legs, 3, searchAlgorithms::aStar, work, memory, path);
    require(report.status == SearchStatus::noPath, "no schedule fits before the required wait");
    oracle.incomplete = true;
    ++oracle.version.revision;
    report = chooseSlots(oracle, legs, 3, searchAlgorithms::aStar, work, memory, path);
    require(report.status == SearchStatus::missingData, "an incomplete model cannot prove no path");
    oracle.incomplete = false;
    ++oracle.version.revision;
    const auto before = work.used();
    report = chooseSlots(oracle, legs, 4, searchAlgorithms::aStar, work, memory, path);
    require(report.status == SearchStatus::found && report.pathSize == 5 && report.cost == 4
                && path[1].action == SearchAction{0} && path[2].action == SearchAction{1}
                && path[3].action == SearchAction{2} && path[4].action == SearchAction{3},
            "the temporal state enables a joint hold and deterministic member order");
    std::printf("schedule-clock members=3 slots=4 work=%llu peak=%zu\n",
                static_cast<unsigned long long>(work.used() - before),
                report.statistics.peakBytes);
    report =
        chooseSlots(oracle, legs, 4, searchAlgorithms::aStar, work, memory, path, {1, 32, 65536});
    require(report.status == SearchStatus::stateLimit,
            "state cap is distinct from exhausted schedule");
    report = chooseSlots(oracle, legs, 4, searchAlgorithms::aStar, work, memory, path, {32, 32, 8});
    require(report.status == SearchStatus::memoryLimit,
            "search bytes also bound the implicit graph");
    WorkBudget limited(8);
    report = chooseSlots(oracle, legs, 4, searchAlgorithms::aStar, limited, memory, path);
    require(report.status == SearchStatus::workLimit && limited.exhausted(),
            "search and slot proof share the cumulative work cap");
    const auto beforeCheck = oracle.checked;
    const auto clock =
        CoordinationSchedule::build(oracle, legs, {0x1p60, 2, 0, 3, 4}, {93, 2}, work);
    constexpr std::array<std::uint64_t, 2> large{0xffffffff, 0xffffffff};
    const auto ids = CoordinationSchedule::build(oracle, large, {0, 2, 0, 3, 4}, {93, 3}, work);
    require(clock.status == SlotStatus::numericRange && ids.status == SlotStatus::numericRange
                && oracle.checked == beforeCheck && memory.live == 0,
            "non-representable clocks and packed IDs fail before any slot callback");
}

void scheduleEpochs() {
    SlotOracle oracle;
    constexpr std::array<std::uint64_t, 3> legs{1, 1, 1};
    WorkBudget work(credits);
    rgn_tests::TrackingResource memory;
    std::array<SearchPathStep, 6> path;
    oracle.reviseDuringCheck = true;
    auto report = chooseSlots(oracle, legs, 4, searchAlgorithms::aStar, work, memory, path);
    require(report.status == SearchStatus::stale && oracle.checked == 1,
            "a revision during proof prevents candidate edges from being published");
    oracle.reviseDuringCheck = false;
    auto source = CoordinationSchedule::build(oracle, legs, {0, 2, 0, 3, 4}, {93, 2}, work);
    SearchRegistry registry;
    auto search = registry.create(
        searchAlgorithms::aStar, *source.schedule, {0}, work, {32, 64, 65536}, memory);
    require(search.query && search.query->advance(64).status == SearchStatus::found,
            "current scheduling query found a path");
    ++oracle.version.revision;
    require(search.query->copyPath(path) == SearchCopyStatus::stale,
            "no stale schedule may be copied for subsequent admission");
}

void scheduleSimultaneous() {
    struct Oracle final : CoordinationScheduleWorld {
        SlotStatus jointStatus{SlotStatus::ready};
        bool jointAdmissible{true};
        SourceRevision revision() const noexcept override {
            return {92, 1};
        }
        SlotStatus exhaustionStatus() const noexcept override {
            return SlotStatus::ready;
        }
        CoordinationSlotCheck check(const CoordinationSlot& slot, WorkContext&) override {
            require(!slot.moves(2), "the completed route always holds");
            if (slot.moves(0) && slot.moves(1))
                return {jointStatus, jointAdmissible};
            return {SlotStatus::ready, slot.index != 0 || !slot.moves(0)};
        }
    } oracle;
    constexpr std::array<std::uint64_t, 3> legs{2, 1, 0};
    constexpr SearchAction joint{legs.size() + 1};
    WorkBudget work(credits);
    rgn_tests::TrackingResource memory;
    std::array<SearchPathStep, 3> path;
    require(chooseSlots(oracle, legs, 2, searchAlgorithms::aStar, work, memory, path).status
                == SearchStatus::noPath,
            "three serialized advances exceed the two-slot horizon");
    for (const auto algorithm : {searchAlgorithms::aStar, searchAlgorithms::dijkstra}) {
        auto built = CoordinationSchedule::build(
            oracle, legs, {0, Corridor::duration, 0, legs.size(), 2, true}, {94, 1}, work);
        require(built.schedule.has_value(), "build the simultaneous schedule");
        const auto report = chooseSlots(*built.schedule, algorithm, work, memory, path);
        require(report.status == SearchStatus::found && report.cost == 2 && report.pathSize == 3,
                "both strategies find the optimal two-slot schedule");
        std::array<std::uint64_t, 3> progress;
        const auto first = built.schedule->readSlot(report, path, 0, progress, work);
        require(path[1].action == joint && first.slot && first.slot->moves(0)
                    && first.slot->moves(1) && !first.slot->moves(2) && !first.slot->holds()
                    && progress == std::array<std::uint64_t, 3>{0, 0, 0},
                "replay the joint advance and its completed hold");
        const auto second = built.schedule->readSlot(report, path, 1, progress, work);
        require(second.slot && second.slot->movingMember() == 0 && second.slot->moves(0)
                    && !second.slot->moves(1) && progress == std::array<std::uint64_t, 3>{1, 1, 0},
                "the remaining leg replays as an individual advance");
        path[2].action = joint;
        progress.fill(99);
        require(built.schedule->readSlot(report, path, 1, progress, work).status
                        == SlotStatus::invalid
                    && progress == std::array<std::uint64_t, 3>{99, 99, 99},
                "a forged joint action cannot alias a single advance or write output");
    }

    std::uint64_t revision = 1;
    const auto checkOutcome = [&](Oracle& world, SearchStatus expected) {
        auto built = CoordinationSchedule::build(
            world, legs, {0, Corridor::duration, 0, legs.size(), 2, true}, {94, ++revision}, work);
        require(
            built.schedule
                && chooseSlots(*built.schedule, searchAlgorithms::aStar, work, memory, path).status
                       == expected,
            "joint refusal and missing observations retain distinct outcomes");
    };
    auto conflicting = oracle;
    conflicting.jointAdmissible = false;
    checkOutcome(conflicting, SearchStatus::noPath);
    auto unknown = oracle;
    unknown.jointStatus = SlotStatus::missingData;
    checkOutcome(unknown, SearchStatus::missingData);
}

void scheduleSubgroups() {
    struct Oracle final : CoordinationScheduleWorld {
        SourceRevision version{92, 1};
        bool blockSubgroups{};
        SourceRevision revision() const noexcept override {
            return version;
        }
        SlotStatus exhaustionStatus() const noexcept override {
            return SlotStatus::ready;
        }
        CoordinationSlotCheck check(const CoordinationSlot& slot, WorkContext&) override {
            return {SlotStatus::ready,
                    !(slot.moves(0) && slot.moves(1))
                        && (!blockSubgroups
                            || !std::holds_alternative<CoordinationSubgroup>(slot.advance))};
        }
    } oracle;
    constexpr std::array<std::uint64_t, 3> legs{1, 1, 2};
    constexpr std::array groups{CoordinationSubgroup{0b101}};
    CoordinationScheduleSettings options{0, Corridor::duration, 0, legs.size(), 2, true};
    WorkBudget work(credits);
    rgn_tests::TrackingResource memory;
    std::array<SearchPathStep, 3> path;
    auto baseline = CoordinationSchedule::build(oracle, legs, options, {94, 1}, work);
    require(
        baseline.schedule
            && chooseSlots(*baseline.schedule, searchAlgorithms::aStar, work, memory, path).status
                   == SearchStatus::noPath,
        "all or one cannot advance the long route in both available slots");
    options.subgroups = groups;
    auto built = CoordinationSchedule::build(oracle, legs, options, {94, 2}, work);
    require(built.schedule.has_value(), "build with an explicit subgroup");
    for (const auto strategy : {searchAlgorithms::aStar, searchAlgorithms::dijkstra}) {
        const auto report = chooseSlots(*built.schedule, strategy, work, memory, path);
        require(report.status == SearchStatus::found && report.cost == 2,
                "configured subgroup allows completion in two slots");
        std::array<std::uint64_t, 3> progress{};
        const auto slot = built.schedule->readSlot(report, path, 0, progress, work);
        require(slot.slot && slot.slot->moves(0) && !slot.slot->moves(1) && slot.slot->moves(2)
                    && !slot.slot->holds() && !slot.slot->movingMember(),
                "the decoded subgroup keeps the exact movers and hold");
        const auto next = built.schedule->readSlot(report, path, 1, progress, work);
        require(next.slot && !next.slot->moves(0) && next.slot->moves(1) && next.slot->moves(2)
                    && progress == std::array<std::uint64_t, 3>{1, 0, 1},
                "the remaining members can use the standard joint action");
        const auto genuine = path[2].action;
        path[2].action = path[1].action;
        progress.fill(99);
        require(built.schedule->readSlot(report, path, 1, progress, work).status
                        == SlotStatus::invalid
                    && progress == std::array<std::uint64_t, 3>{99, 99, 99},
                "a subgroup containing a finished member cannot write decoded progress");
        path[2].action = genuine;
        auto stale = report;
        ++stale.revision.revision;
        WorkBudget shortDecode(legs.size());
        require(built.schedule->readSlot(stale, path, 0, progress, work).status == SlotStatus::stale
                    && built.schedule->readSlot(report, path, 0, progress, shortDecode).status
                           == SlotStatus::workLimit
                    && progress == std::array<std::uint64_t, 3>{99, 99, 99},
                "stale and over-budget subgroup replay keep caller storage unchanged");
    }
    oracle.blockSubgroups = true;
    ++oracle.version.revision;
    auto blocked = CoordinationSchedule::build(oracle, legs, options, {94, 3}, work);
    require(
        blocked.schedule
            && chooseSlots(*blocked.schedule, searchAlgorithms::aStar, work, memory, path).status
                   == SearchStatus::noPath,
        "the host can refuse the subgroup's complete physical slot");
}

void scheduleSubgroupLimits() {
    SlotOracle oracle;
    constexpr std::array<std::uint64_t, 3> legs{1, 1, 2};
    constexpr std::array groups{CoordinationSubgroup{0b101}};
    CoordinationScheduleSettings options{0, Corridor::duration, 0, legs.size(), 2, true};
    WorkBudget work(credits);
    for (const auto mask : {0b001u, 0b111u, 0b1001u}) {
        const std::array invalid{CoordinationSubgroup{mask}};
        options.subgroups = invalid;
        require(CoordinationSchedule::build(oracle, legs, options, {94, 1}, work).status
                    == SlotStatus::invalid,
                "a subgroup must contain a proper subset of at least two known members");
    }
    constexpr std::array duplicates{groups.front(), groups.front()};
    options.subgroups = duplicates;
    require(CoordinationSchedule::build(oracle, legs, options, {94, 1}, work).status
                == SlotStatus::invalid,
            "duplicate masks cannot alias distinct actions");
    options.subgroups = groups;
    WorkBudget shortBuild(legs.size());
    require(CoordinationSchedule::build(oracle, legs, options, {94, 1}, shortBuild).status
                == SlotStatus::workLimit,
            "the explicit list is charged before validation");
    auto built = CoordinationSchedule::build(oracle, legs, options, {94, 1}, work);
    struct Sink final : SearchTransitionSink {
        bool offer(const SearchTransition&) override {
            ++offered;
            return true;
        }
        std::size_t offered{};
    } sink;
    WorkBudget shortExpansion(2 * legs.size() + 2);
    rgn_tests::TrackingResource memory;
    WorkContext context{shortExpansion, memory};
    require(built.schedule && built.schedule->expand({0}, sink, context) == SlotStatus::workLimit
                && oracle.checked == 1 && !sink.offered && !memory.live,
            "a subgroup cannot call the host after its decode budget is refused");
}

void scheduleAutomaticSubgroups() {
    struct Oracle final : CoordinationScheduleWorld {
        SourceRevision version{92, 1};
        SlotStatus subgroupStatus{SlotStatus::ready};
        bool block{};
        SourceRevision revision() const noexcept override {
            return version;
        }
        SlotStatus exhaustionStatus() const noexcept override {
            return SlotStatus::ready;
        }
        CoordinationSlotCheck check(const CoordinationSlot& slot, WorkContext&) override {
            if (const auto* group = std::get_if<CoordinationSubgroup>(&slot.advance))
                return {subgroupStatus, !block && group->mask == 0b101};
            return {SlotStatus::ready, !(slot.moves(0) && slot.moves(1))};
        }
    } oracle;
    constexpr std::array<std::uint64_t, 3> legs{1, 1, 2};
    CoordinationScheduleSettings options{0, Corridor::duration, 0, legs.size(), 2, true};
    WorkBudget work(credits);
    rgn_tests::TrackingResource memory;
    std::array<SearchPathStep, 3> path;
    const auto build = [&](std::uint64_t limit) {
        options.maximumAutomaticSubgroups = limit;
        return CoordinationSchedule::build(
            oracle, legs, options, {94, ++oracle.version.revision}, work);
    };
    auto capped = build(1);
    require(capped.schedule
                && chooseSlots(*capped.schedule, searchAlgorithms::aStar, work, memory, path).status
                       == SearchStatus::unsupported,
            "the first proposal misses the feasible mask without proving no path");

    auto built = build(3);
    std::array<std::uint64_t, 3> progress;
    for (const auto strategy : {searchAlgorithms::aStar, searchAlgorithms::dijkstra}) {
        require(built.schedule.has_value(), "build the automatic subgroup policy");
        const auto report = chooseSlots(*built.schedule, strategy, work, memory, path);
        require(report.status == SearchStatus::found && report.cost == 2 && path[1].action
                    && path[1].action->value == 6,
                "both searches find the second deterministic proposal");
        const auto slot = built.schedule->readSlot(report, path, 0, progress, work);
        require(slot.slot && slot.slot->moves(0) && !slot.slot->moves(1) && slot.slot->moves(2),
                "the automatic action replays the exact advancing and holding members");
        progress.fill(99);
        WorkBudget shortDecode(2 * legs.size() + 1);
        require(built.schedule->readSlot(report, path, 0, progress, shortDecode).status
                        == SlotStatus::workLimit
                    && progress == std::array<std::uint64_t, 3>{99, 99, 99},
                "automatic replay charges mask generation before writing caller storage");
        const auto genuine = path[1].action;
        --path[1].action->value;
        require(built.schedule->readSlot(report, path, 0, progress, work).status
                        == SlotStatus::invalid
                    && progress == std::array<std::uint64_t, 3>{99, 99, 99},
                "another proposal ordinal cannot replay the chosen target");
        path[1].action = genuine;
        auto stale = report;
        --stale.revision.revision;
        require(built.schedule->readSlot(stale, path, 0, progress, work).status
                    == SlotStatus::stale,
                "the automatic list is tied to the report revision");
    }
    oracle.block = true;
    auto blocked = build(3);
    require(
        blocked.schedule
            && chooseSlots(*blocked.schedule, searchAlgorithms::aStar, work, memory, path).status
                   == SearchStatus::noPath,
        "complete proposals retain a proved negative result");
    oracle.subgroupStatus = SlotStatus::missingData;
    auto uncovered = build(1);
    require(
        uncovered.schedule
            && chooseSlots(*uncovered.schedule, searchAlgorithms::aStar, work, memory, path).status
                   == SearchStatus::missingData
            && !memory.live,
        "missing physical coverage takes priority over truncated proposals and releases memory");
}

void schedulePrefix() {
    struct Oracle final : CoordinationScheduleWorld {
        bool onlyHold{};
        SourceRevision revision() const noexcept override {
            return {92, 1};
        }
        SlotStatus exhaustionStatus() const noexcept override {
            return SlotStatus::ready;
        }
        CoordinationSlotCheck check(const CoordinationSlot& slot, WorkContext&) override {
            return {SlotStatus::ready,
                    slot.holds()
                        || (!onlyHold && slot.index == 1 && slot.moves(0) && !slot.moves(1))};
        }
    } oracle;
    constexpr std::array<std::uint64_t, 2> legs{2, 2};
    WorkBudget work(credits);
    rgn_tests::TrackingResource memory;
    std::array<SearchPathStep, 3> path;
    auto built = CoordinationSchedule::build(
        oracle, legs, {0, Corridor::duration, 0, legs.size(), 2, true, true}, {95, 1}, work);
    require(built.schedule.has_value(), "build a progressing-prefix schedule");
    for (const auto algorithm : {searchAlgorithms::aStar, searchAlgorithms::dijkstra}) {
        const auto report = chooseSlots(*built.schedule, algorithm, work, memory, path);
        require(report.status == SearchStatus::found && report.cost == 5 && report.pathSize == 3,
                "a proved hold and one advance produce a progressing prefix");
        std::array<std::uint64_t, 2> progress;
        const auto hold = built.schedule->readSlot(report, path, 0, progress, work);
        const auto advance = built.schedule->readSlot(report, path, 1, progress, work);
        require(hold.slot && hold.slot->holds() && advance.slot && advance.slot->moves(0)
                    && !advance.slot->moves(1),
                "replay the copied prefix before either route is complete");
        --path.back().state.value;
        progress.fill(99);
        require(built.schedule->readSlot(report, path, 0, progress, work).status
                        == SlotStatus::invalid
                    && progress == std::array<std::uint64_t, 2>{99, 99},
                "a forged zero-progress endpoint cannot publish a slot");
    }
    Oracle stationary;
    stationary.onlyHold = true;
    auto blocked = CoordinationSchedule::build(
        stationary, legs, {0, Corridor::duration, 0, legs.size(), 2, true, true}, {95, 2}, work);
    require(
        blocked.schedule
            && chooseSlots(*blocked.schedule, searchAlgorithms::aStar, work, memory, path).status
                   == SearchStatus::noPath,
        "holding for the whole horizon is no progress");
}

void corridorDenied() {
    for (const bool ground : {true, false}) {
        Corridor corridor(ground, false);
        auto& a = corridor.left;
        auto& b = corridor.right;
        const auto lateral = prepareMovement(
            *corridor.models[0],
            {corridorState(ground, 0), corridorState(ground, 0, .75), {1}, Corridor::duration},
            a.world,
            Corridor::checks,
            corridor.work,
            corridor.memory);
        require(!lateral.candidate && lateral.status == MovementStatus::refused
                    && lateral.refusal == MovementRefusal::collision,
                "closing the bay prevents lateral escape in both domains");
        const auto west = a.host.snapshot(), east = b.host.snapshot();
        auto moving = corridor.nominate(a, east.state, true);
        auto opposing = corridor.nominate(b, west.state, false);
        corridor.beginPeer(b, *opposing);
        const auto result = corridor.propose(a, *moving, *opposing->engagement());
        require(!result.command && result.update.report.problem.refusal == MovementRefusal::coverage
                    && a.host.snapshot().version == west.version && !a.host.snapshot().owner
                    && a.host.physicsSteps == 0 && b.host.physicsSteps == 0,
                "static paths are valid but a head-on exchange fails before a physical step");
    }
}

void corridorHandoff() {
    Corridor corridor(true, true);
    auto& a = corridor.left;
    auto& b = corridor.right;
    auto moving = corridor.nominate(a, corridorState(true, 0), true);
    auto holding = corridor.nominate(b, b.host.snapshot().state, false);
    corridor.beginPeer(b, *holding);
    const auto offered = corridor.propose(a, *moving, *holding->engagement());
    require(offered.command.has_value(), "candidate has the first hold's permit");
    for (unsigned i = 0; i < Corridor::ticks; ++i)
        corridor.apply(b, *holding, holding->propose(b.host.snapshot(), Corridor::tick));
    require(!b.host.snapshot().owner && holding->report().phase == ExecutionPhase::completed,
            "the holder reaches its observed terminal receipt");
    auto replacement = corridor.nominate(b, b.host.snapshot().state, false);
    corridor.beginPeer(b, *replacement);
    const auto before = a.host.snapshot();
    const auto refused = a.host.submit(*offered.command, corridor.actual);
    require(refused.status == ExecutionReceiptStatus::declined
                && refused.problem.movement == MovementStatus::stale
                && a.host.snapshot().version == before.version && !a.host.snapshot().owner,
            "a subsequent stationary hold cannot spend the old permit");
}

void corridorResources() {
    Corridor corridor(false, true);
    auto& a = corridor.left;
    auto& b = corridor.right;
    auto capped = avoidanceSettings;
    capped.maximumNeighbors = 0;
    auto moving = corridor.nominate(a, corridorState(false, 0), true, capped);
    auto waiting = corridor.nominate(b, b.host.snapshot().state, false);
    corridor.beginPeer(b, *waiting);
    const auto refused = corridor.propose(a, *moving, *waiting->engagement());
    require(!refused.command && refused.update.report.problem.movement == MovementStatus::phaseLimit
                && !a.host.snapshot().owner,
            "the protected waiter counts against the configured neighbor capacity");
}
}
int main(int argc, char** argv) {
    try {
        const std::string_view mode = argc > 1 ? argv[1] : "";
        if (argc == 3
            && (mode == "profile" || mode == "profile-coordination"
                || mode == "profile-corridor")) {
            std::size_t count{};
            const std::string_view s = argv[2];
            auto v = std::from_chars(s.data(), s.data() + s.size(), count);
            if (v.ec != std::errc{} || v.ptr != s.data() + s.size() || !count || count > 1000000)
                return 2;
            if (mode == "profile-coordination") {
                for (std::size_t i = 0; i < count; ++i)
                    coordinationCrossing(false);
                std::printf("sets=%zu crossings=%zu arrivals=%zu\n", count, count * 2, count * 4);
                return 0;
            }
            if (mode == "profile-corridor") {
                for (std::size_t i = 0; i < count; ++i)
                    corridorPass(false);
                std::printf("sets=%zu exchanges=%zu arrivals=%zu\n", count, count * 2, count * 4);
                return 0;
            }
            Metrics total;
            for (std::size_t i = 0; i < count; ++i) {
                auto m = native();
                total.work += m.work;
                total.steps += m.steps;
                total.journeys += m.journeys;
                total.curved += m.curved;
                total.smoothed += m.smoothed;
                total.peak = std::max(total.peak, m.peak);
            }
            std::printf(
                "sets=%zu journeys=%zu curved=%zu smoothed=%zu work=%llu steps=%llu peak_pmr=%zu\n",
                count,
                total.journeys,
                total.curved,
                total.smoothed,
                static_cast<unsigned long long>(total.work),
                static_cast<unsigned long long>(total.steps),
                total.peak);
            return 0;
        }
        if (argc != 2)
            return 2;
        const std::string_view c = argv[1];
        if (c == "configuration")
            configuration();
        else if (c == "composition")
            composition();
        else if (c == "fluent-recovery")
            recoveryOnSmoothedGuide(true);
        else if (c == "recovery-policy-configuration")
            recoveryPolicyConfiguration();
        else if (c == "retarget-journeys")
            retargetJourneys();
        else if (c == "retarget-capabilities")
            retargetCapabilities();
        else if (c == "retarget-receipts")
            retargetReceipts();
        else if (c == "retarget-resources")
            retargetResources();
        else if (c == "retarget-epochs")
            retargetEpochs();
        else if (c == "recovery-policy-junctions")
            recoveryPolicyJunctions();
        else if (c == "recovery-policy-refusals")
            recoveryPolicyRefusals();
        else if (c == "recovery-policy-resources")
            recoveryPolicyResources();
        else if (c == "recovery-policy-authority")
            recoveryPolicyAuthority();
        else if (c == "recovery")
            recoveryOnSmoothedGuide();
        else if (c == "transactions")
            transactions();
        else if (c == "authority")
            authority();
        else if (c == "resources")
            resources();
        else if (c == "avoidance-configuration")
            avoidanceConfiguration();
        else if (c == "avoidance-journeys")
            avoidanceJourneys();
        else if (c == "avoidance-epochs")
            avoidanceEpochs();
        else if (c == "avoidance-geometry")
            avoidanceGeometry();
        else if (c == "avoidance-resources")
            avoidanceResources();
        else if (c == "coordination-crossing")
            coordinationCrossing();
        else if (c == "coordination-geometry")
            coordinationGeometry();
        else if (c == "coordination-receipts")
            coordinationReceipts();
        else if (c == "coordination-epochs")
            coordinationEpochs();
        else if (c == "coordination-resources")
            coordinationResources();
        else if (c == "coordination-permit")
            coordinationPermit();
        else if (c == "coordination-permit-receipt")
            coordinationPermitReceipt();
        else if (c == "coordination-protected-stop")
            coordinationProtectedStop();
        else if (c == "coordination-revoke-offer")
            coordinationRevokeOffer();
        else if (c == "coordination-revoke-active")
            coordinationProtectedStop(true);
        else if (c == "coordination-revoke-receipts")
            coordinationRevokeReceipts();
        else if (c == "coordination-revoke-epochs")
            coordinationRevokeEpochs();
        else if (c == "coordination-revoke-resources")
            coordinationRevokeResources();
        else if (c == "contingency-geometry")
            contingencyGeometry();
        else if (c == "contingency-execution")
            contingencyExecution();
        else if (c == "contingency-binding")
            contingencyBinding();
        else if (c == "contingency-resources")
            contingencyResources();
        else if (c == "contingency-window-execution")
            contingencyWindowExecution();
        else if (c == "contingency-window-late")
            contingencyWindowLate();
        else if (c == "contingency-window-conflict")
            contingencyWindowConflict();
        else if (c == "contingency-window-binding")
            contingencyWindowBinding();
        else if (c == "contingency-window-resources")
            contingencyWindowResources();
        else if (c == "corridor-pass")
            corridorPass();
        else if (c == "corridor-denied")
            corridorDenied();
        else if (c == "corridor-handoff")
            corridorHandoff();
        else if (c == "corridor-resources")
            corridorResources();
        else if (c == "schedule-corridor")
            scheduledCorridor();
        else if (c == "schedule-refusals")
            scheduleRefusals();
        else if (c == "schedule-bounds")
            scheduleBounds();
        else if (c == "schedule-epochs")
            scheduleEpochs();
        else if (c == "schedule-simultaneous")
            scheduleSimultaneous();
        else if (c == "schedule-subgroups")
            scheduleSubgroups();
        else if (c == "schedule-subgroup-limits")
            scheduleSubgroupLimits();
        else if (c == "schedule-automatic-subgroups")
            scheduleAutomaticSubgroups();
        else if (c == "schedule-prefix")
            schedulePrefix();
        else if (c == "schedule-replay-stale")
            scheduleReplayStale();
        else if (c == "schedule-replay-receipts")
            scheduleReplayReceipts();
        else if (c == "schedule-replay-boundary")
            scheduleReplayBoundary();
        else if (c == "schedule-replay-authority")
            scheduleReplayAuthority();
        else
            return 2;
        std::printf("navigation following %s passed\n", argv[1]);
        return 0;
    } catch (const std::exception& e) {
        std::fprintf(stderr, "navigation following: %s\n", e.what());
        return 1;
    }
}
