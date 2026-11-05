// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/navigation/navigation.h>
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
struct Chain final : MovementSource {
    std::array<MovementState, 5> states{{{{0, 2, 0}, {}, {}, 0},
                                         {{2, 2, 0}, {}, {}, 0},
                                         {{2, 2, 2}, {}, {}, 0},
                                         {{4, 2, 2}, {}, {}, 0},
                                         {{6, 2, 4}, {}, {}, 0}}};
    std::shared_ptr<const MovementModel> model =
        MovementBuilder(demo::flying({20, 40, 20, 10}, {1, 1, 0}, 100)).build({20, 1}).model;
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
    std::shared_ptr<Chain> source = std::make_shared<Chain>();
    std::shared_ptr<SceneWorld> world = std::make_shared<SceneWorld>(
        BoxBodyWorld{{1}, {50, 1}, {}, {.1, .1, .1}, false, 0, 20}, std::vector<Platform>{});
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
                     std::string_view key = steeringAlgorithms::seek)
        : options([&] {
              auto s = settings(persistent);
              s.following->maximumPolicyBytes = policyBytes;
              s.following->selection.strategy = key;
              return s;
          }()),
          configuration(config(options, setup, memory)),
          host(*world,
               *world,
               {1},
               source->states[0],
               {2, 1000, 20, 20, 1e-7, 1e-7, 1e-7, 65536, ForceConstraint::freeSpace, 1e-7}),
          actual{physics, memory} {
        world->domain = Aabb::fromCorners({-5, -5, -5}, {10, 10, 10});
        NavigationBuilder b;
        b.body({1}, world).configuration(configuration).source(source, {0}, {4});
        if (persistent) {
            auto made = b.planning(world)
                            .search(incremental)
                            .buildSession(source->states[0],
                                          source->states[4],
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
                source->states[0], source->states[4], {41, 1}, planning, memory);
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
    ExecutionProposal propose() {
        return plan ? execution->propose(host.observe({1}, actual), .125)
                    : *session->propose(host.observe({1}, actual), .125);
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
    memory.tracked.refuse = true;
    auto shared = NavigationConfigurationBuilder().base(base).resolve({8, 1}, limits, work, memory);
    memory.tracked.refuse = false;
    require(shared.configuration && shared.configuration->followingStatistics().sharedTable
                && shared.configuration->values().following->weights.data()
                       == base.values().following->weights.data(),
            "unchanged base shares block without allocation");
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
                    const std::array<Triangle, 2> floor{
                        {{{0, 0, 0}, {0, 0, 8}, {8, 0, 8}}, {{0, 0, 0}, {8, 0, 8}, {8, 0, 0}}}};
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
                    require(plan->report().phase == NavigationPhase::ready,
                            "native static proposal ready");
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
}
int main(int argc, char** argv) {
    try {
        if (argc == 3 && std::string_view(argv[1]) == "profile") {
            std::size_t count{};
            const std::string_view s = argv[2];
            auto v = std::from_chars(s.data(), s.data() + s.size(), count);
            if (v.ec != std::errc{} || v.ptr != s.data() + s.size() || !count || count > 1000000)
                return 2;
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
        else if (c == "transactions")
            transactions();
        else if (c == "authority")
            authority();
        else if (c == "resources")
            resources();
        else
            return 2;
        std::printf("navigation following %s passed\n", argv[1]);
        return 0;
    } catch (const std::exception& e) {
        std::fprintf(stderr, "navigation following: %s\n", e.what());
        return 1;
    }
}
