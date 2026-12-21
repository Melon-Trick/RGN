// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/navigation/navigation.h>
#include <rgn/navigation/calibration.h>
#include <rgn/mission/robot.h>
#include <rgn/movement/movement_builder.h>
#include <rgn/support/quota_resource.h>
#include "support/box_world.h"
#include "support/robot_trace.h"
#include "support/volume_scene.h"
#include "support/tracking_resource.h"
#include "simulation/force_host.h"
#include <array>
#include <charconv>
#include <chrono>
#include <thread>
#include <cmath>
#include <cstdio>
#include <ctime>
#include <vector>
#include <limits>
#include <type_traits>

namespace {
using namespace rgn;
using namespace rgn::studio::simulation;
constexpr std::uint64_t credits = 100000000;
void require(bool condition, const char* message) {
    if (!condition)
        throw std::runtime_error(message);
}
struct Sampler final : GroundStateSampler {
    std::function<void()> callback;
    SourceRevision version{10, 1};
    SourceRevision revision() const noexcept override {
        return version;
    }
    SearchSourceStatus sample(const GroundMesh& mesh,
                              std::uint32_t,
                              Vec3 local,
                              GroundStateSink& sink,
                              WorkContext&) override {
        if (callback)
            callback();
        const auto p = mesh.frame().toWorld(local);
        if (!p)
            return SearchSourceStatus::numericRange;
        // This host's body reference/contact plane is y=0, independent of the
        // Recast rasterized surface offset. Same mapping as the real test host.
        return sink.offer({{p->x, 0, p->z}, {}, MovementSupport{1}, 0})
                   ? SearchSourceStatus::ready
                   : SearchSourceStatus::invalid;
    }
};
struct Contacts final : GroundContacts {
    bool flight;
    explicit Contacts(bool value) : flight(value) {}
    double plane() const noexcept override {
        return flight ? -100 : 0;
    }
    std::optional<MovementSupport> contact(Vec3, Vec3) const override {
        return flight ? std::nullopt : std::optional{MovementSupport{1}};
    }
    bool covers(const Aabb&) const override {
        return !flight;
    }
};
struct RetiringWorld final : MovementWorld {
    std::shared_ptr<MovementWorld> world;
    std::function<void()> onDestroy;
    explicit RetiringWorld(std::shared_ptr<MovementWorld> value) : world(std::move(value)) {}
    ~RetiringWorld() {
        if (onDestroy)
            onDestroy();
    }
    SourceRevision revision() const noexcept override {
        return world->revision();
    }
    Vec3 gravity() const noexcept override {
        return world->gravity();
    }
    MovementBodyCheck
    validate(const MovementCandidate& c, MovementTrajectory& t, WorkContext& w) override {
        return world->validate(c, t, w);
    }
};
NavigationSettings settings() {
    return {std::string(searchAlgorithms::lpaStar),
            {128, 128, 1 << 23},
            {1 << 20, 1e-7, 1e-7},
            {128, 1 << 22, 1 << 20},
            {1e-6, 1e-6, 1e-6, .125, 1 << 16},
            1 << 20,
            NavigationIncrementalResources{1 << 20, 128}};
}
NavigationConfiguration resolve(const NavigationSettings& values) {
    auto result = NavigationConfigurationBuilder()
                      .common(values, {60, 1})
                      .requestPolicy({})
                      .resolve({61, 1}, 256);
    require(bool(result.configuration), "fixture navigation configuration");
    return std::move(*result.configuration);
}
struct Fixture {
    std::shared_ptr<rgn_tests::TrackingResource> storage =
        std::make_shared<rgn_tests::TrackingResource>();
    rgn_tests::TrackingResource& memory = *storage;
    bool flight, detour;
    std::shared_ptr<Sampler> sampler = std::make_shared<Sampler>();
    std::shared_ptr<GroundMesh> mesh;
    std::shared_ptr<Volume> volume;
    std::shared_ptr<rgn_tests::BoxWorld> current, snapshot;
    NavigationConfiguration config = resolve(settings());
    IncrementalSearchRegistry registry;
    MovementState initial, terminal;
    std::array<double, 2> durations{2, 3};
    std::array<MovementChoice, 1> choices;
    std::array<VolumeMovementVariant, 1> variants{{{{}, 0}}};
    std::vector<SearchState> changed;
    explicit Fixture(bool flying = true,
                     bool around = false,
                     std::uint64_t generation = 1,
                     std::optional<Aabb> roof = {})
        : flight(flying), detour(around),
          initial{{1, flight ? 2. : 0., 1},
                  {},
                  flight ? std::nullopt : std::optional{MovementSupport{1}},
                  0},
          terminal{{7, flight ? 2. : 0., 1}, {}, initial.support, 0} {
        auto made = MovementBuilder()
                        .kinematics({100, 100, 100, 10},
                                    flight ? MovementMetric::spatial : MovementMetric::gravityPlane)
                        .objective({1, 0, 0})
                        .contacts(flight ? MovementContact::endpointSupport
                                         : MovementContact::continuousSupport,
                                  flight ? EndpointSupport::forbidden : EndpointSupport::required)
                        .velocityTransfer({})
                        .controlAcceleration(100)
                        .build({20, 1});
        require(bool(made.model), "host declarative movement");
        choices[0] = {made.model, 100, durations};
        WorkBudget build(credits);
        if (flight) {
            rgn_tests::BoxVolumeGeometry geometry;
            if (roof)
                geometry.solids.push_back(*roof);
            if (detour)
                geometry.solids.push_back(obstacle());
            auto result = SparseVolumeBuilder().build(
                geometry,
                {rgn_tests::box({0, 0, 0}, {8, 8, 8}), {}, {31, generation}},
                VolumeSettings(2),
                {1 << 20, 1 << 22, 1024},
                build,
                memory);
            require(bool(result.volume), "native Volume fixture");
            volume = std::move(result.volume);
            changed = {{0}, {1}};
            struct Collect final : VolumeCellSink {
                std::vector<SearchState>& ids;
                explicit Collect(std::vector<SearchState>& ids) : ids(ids) {}
                bool offer(const VolumeCell& c) override {
                    if (c.region == VolumeRegion::free)
                        ids.push_back({2 + std::uint64_t(c.id.value)});
                    return true;
                }
            } sink(changed);
            WorkContext context{build, memory};
            require(volume->visit(volume->bounds(), sink, 1 << 20, context).status
                        == VolumeStatus::ready,
                    "complete native Volume identity batch");
        } else {
            const std::array<Triangle, 2> floor{
                {{{0, 0, 0}, {0, 0, 8}, {8, 0, 8}}, {{0, 0, 0}, {8, 0, 8}, {8, 0, 0}}}};
            auto result =
                RecastGroundBuilder().build({floor,
                                             {{}, GroundUpAxis::positiveY},
                                             rgn_tests::box({-1, -1, -1}, {9, 3, 9}),
                                             {21, generation}},
                                            {.5, .25, 1, .2, .5, 45, 1.3F, 12, 0, 0, 6, .0001},
                                            {1 << 22, 1 << 20, 1024},
                                            build,
                                            memory);
            require(bool(result.mesh), "native Ground fixture");
            mesh = std::move(result.mesh);
            // Conservative complete superset under the native source's public
            // maximumStates=128. IDs beyond its directory are explicitly absent.
            for (std::uint64_t i = 0; i < 128; ++i)
                changed.push_back({i});
        }
        current = world(1, false);
        snapshot = world(1, false);
    }
    std::shared_ptr<rgn_tests::BoxWorld> world(std::uint64_t epoch, bool blocked) const {
        auto value = std::make_shared<rgn_tests::BoxWorld>();
        value->version = {7, epoch};
        value->shape = studio::simulation::BodyBoxes({.1, .1, .1});
        value->field = flight ? Vec3{} : Vec3{0, -10, 0};
        if (detour)
            value->obstacles.push_back(obstacle());
        if (blocked)
            value->obstacles.push_back(rgn_tests::box({3, -1, -1}, {5, 9, 9}));
        return value;
    }
    static Aabb obstacle() {
        return rgn_tests::box({3, -.5, -.5}, {5, 5, 4});
    }
    void publish(std::uint64_t epoch, bool blocked) {
        auto next = world(epoch, blocked);
        current->version = next->version;
        current->obstacles = next->obstacles;
    }
    NavigationBuilder builder() {
        auto b = NavigationBuilder()
                     .body({1}, current)
                     .planning(snapshot)
                     .configuration(config)
                     .search(registry)
                     .movements(choices);
        if (flight)
            b.volume(volume, variants, {1 << 20, 1 << 20, 1024});
        else
            b.ground(mesh, sampler, {8, 1}, {128, 1 << 20});
        return b;
    }
    NavigationSessionBuild build(WorkBudget& work) {
        return builder().buildSession(initial, terminal, {{22, 1}, {40, 1}, {41, 1}}, work, memory);
    }
    SearchChangeSet changes(SourceRevision from, SourceRevision to) {
        WorkBudget producer(credits);
        auto result = SearchChangeSetBuilder().states(changed).build(
            from, to, {128, 1 << 20}, producer, memory);
        require(bool(result.changes), "explicit complete shared change set");
        return std::move(*result.changes);
    }
};
NavigationSessionReport finish(NavigationSession& session) {
    for (unsigned i = 0; i < 10000; ++i) {
        auto r = session.advance(64);
        if (r.phase != NavigationSessionPhase::planning)
            return r;
    }
    throw std::runtime_error("session did not settle within fixture bound");
}
void ready(NavigationSession& session) {
    const auto r = finish(session);
    if (r.phase != NavigationSessionPhase::ready)
        std::fprintf(stderr,
                     "session phase=%d issue=%d search=%d source=%d movement=%d\n",
                     int(r.phase),
                     int(r.problem.issue),
                     int(r.search.search.status),
                     int(r.problem.source),
                     int(r.problem.movement));
    require(r.phase == NavigationSessionPhase::ready,
            "native session produces physically prepared route");
}
ForceBodySettings forceSettings(bool flight) {
    return {2,
            1000,
            20,
            20,
            1e-7,
            1e-7,
            1e-7,
            1 << 16,
            flight ? ForceConstraint::freeSpace : ForceConstraint::support,
            1e-7};
}
void run(NavigationSession& session,
         ForceHost& host,
         WorkContext& context,
         ExecutionPhase terminal) {
    for (unsigned i = 0; i < 10000 && session.execution()->phase != terminal; ++i) {
        if (const auto* pending = session.pending()) {
            if (host.stopping())
                host.safetyTick(.125, context);
            session.acknowledge(host.reconcile(pending->execution(), pending->sequence(), context));
            continue;
        }
        auto result = session.propose(host.observe({1}, context), .125);
        require(result && result->command, "delegated execution command");
        session.acknowledge(host.submit(*result->command, context));
    }
    require(session.execution()->phase == terminal && !host.snapshot().owner,
            "observed completion/release through existing authority");
}
NavigationSessionReport framedFinish(NavigationSession& session, WorkBudget& work, bool repair) {
    using namespace std::chrono_literals;
    const auto initial = work.used();
    for (auto limits : {NavigationFrameLimits{0, 1s},
                        NavigationFrameLimits{1, 0ns},
                        NavigationFrameLimits{1, -1ns}}) {
        auto frame = session.advanceFrame(limits);
        const auto expected = !limits.maximumSteps           ? NavigationFrameStop::stepLimit
                              : limits.maximumElapsed == 0ns ? NavigationFrameStop::timeLimit
                                                             : NavigationFrameStop::invalidLimits;
        require(frame.stop == expected && !frame.steps && work.used() == initial
                    && session.report().phase == NavigationSessionPhase::planning
                    && !session.prepared(),
                "zero or invalid slice never consumes a step or proves no path");
    }
    std::uint64_t validated = 0;
    for (unsigned i = 0; i < 10000; ++i) {
        const auto before = work.used();
        auto frame = session.advanceFrame({1, 1s});
        const auto report = session.report();
        const auto active = repair ? frame.repair : frame.preparation;
        const auto unused = repair ? frame.preparation : frame.repair;
        require(frame.steps == 1 && frame.workUsed == work.used() && frame.workLimit == work.limit()
                    && frame.elapsed == active.elapsed + frame.validation.elapsed
                    && unused.elapsed == 0ns
                    && active.credits + frame.validation.credits == work.used() - before
                    && !unused.credits,
                "one-step stage accounting");
        validated += frame.validation.credits;
        if (frame.stop == NavigationFrameStop::settled) {
            require(report.phase != NavigationSessionPhase::planning && !frame.validationPending
                        && (report.phase != NavigationSessionPhase::ready || validated),
                    "assembled sessions validate before publication");
            return report;
        }
        require(report.phase == NavigationSessionPhase::planning && !session.prepared(),
                "resumable frame");
    }
    throw std::runtime_error("framed session did not settle");
}

void native(std::string_view strategy = searchAlgorithms::lpaStar) {
    for (bool detour : {false, true})
        for (bool flight : {false, true}) {
            Fixture f(flight, detour);
            auto options = settings();
            options.strategy = strategy;
            f.config = resolve(options);
            WorkBudget initial(credits);
            auto made = f.build(initial);
            require(bool(made.session), "high-level native session built");
            require(framedFinish(*made.session, initial, false).phase
                        == NavigationSessionPhase::ready,
                    "framed initial preparation");
            auto blocked = f.world(2, true);
            auto batch = f.changes({40, 1}, {40, 2});
            WorkBudget repair(credits);
            f.publish(2, true);
            require(made.session->update(blocked, batch, {41, 2}, repair).accepted(),
                    "native world update committed");
            require(framedFinish(*made.session, repair, true).phase
                        == NavigationSessionPhase::noPath,
                    "complete wall yields noPath, not failed or fake route");
            auto opened = f.world(3, false);
            auto next = f.changes({40, 2}, {40, 3});
            WorkBudget reopen(credits);
            f.publish(3, false);
            require(made.session->update(opened, next, {41, 3}, reopen).accepted(),
                    "native reopening reuses same session/source");
            const auto r = framedFinish(*made.session, reopen, true);
            require(r.phase == NavigationSessionPhase::ready && r.search.episode == 3
                        && r.source == SourceRevision{22, 1}
                        && r.search.graph == SourceRevision{40, 3},
                    "stable source and explicit graph/request episodes");
            std::vector<SearchPathStep> path(r.search.search.pathSize);
            require(made.session->copyPath(path) == SearchCopyStatus::copied
                        && path.front().state == r.initial && path.back().state == r.terminal
                        && path.back().cost == r.search.search.cost && made.session->prepared()
                        && made.session->prepared()->request().initial == f.initial
                        && made.session->prepared()->request().terminal == f.terminal,
                    "revision-stamped path and physical proposal inspectable before actuation");
            if (detour)
                require(path.size() > 2 && made.session->prepared()->phases().size() > 1,
                        "obstacle forces a real multi-phase native detour");
            const auto preparedWork = reopen.used();
            Contacts contacts(flight);
            ForceHost host(*f.current, contacts, {1}, f.initial, forceSettings(flight));
            WorkBudget authority(credits), physics(credits);
            WorkContext context{physics, f.memory};
            require(made.session->admit({42, 1}, authority).status
                        == NavigationAdmissionStatus::ready,
                    "explicit authority creation");
            run(*made.session, host, context, ExecutionPhase::completed);
            require((host.snapshot().state.position - f.terminal.position).length() <= 1e-6
                        && host.physicsSteps > 0,
                    "actual body reaches native destination");
            require(reopen.used() == preparedWork && authority.used() > 0 && physics.used() > 0,
                    "planning/execution/physics have distinct grants");
            std::printf(
                "session %s %s episode=%llu planning=%llu execution=%llu physics=%llu steps=%llu\n",
                flight ? "Volume" : "Ground",
                detour ? "detour" : "direct",
                static_cast<unsigned long long>(r.search.episode),
                static_cast<unsigned long long>(reopen.used()),
                static_cast<unsigned long long>(authority.used()),
                static_cast<unsigned long long>(physics.used()),
                static_cast<unsigned long long>(host.physicsSteps));
        }
}
void selection() {
    Fixture f;
    WorkBudget work(credits);
    auto values = settings();
    values.incremental.reset();
    f.config = resolve(values);
    require(f.build(work).problem.issue == NavigationIssue::invalidSettings && work.used() == 0,
            "missing incremental section rejected before generation");
    for (auto key : {searchAlgorithms::aStar, searchAlgorithms::dijkstra}) {
        values = settings();
        values.strategy = key;
        f.config = resolve(values);
        auto made = f.build(work);
        require(!made.session && made.strategy == IncrementalCreationStatus::unknownStrategy,
                "incremental registry never aliases absent/static strategy");
    }
    values = settings();
    NavigationOverrides profile, request;
    profile.search = SearchLimits{0, 128, 1 << 23};
    request.search = values.search;
    auto configured = NavigationConfigurationBuilder()
                          .common(values, {60, 1})
                          .profile(profile, {60, 2})
                          .request(request, {60, 3})
                          .requestPolicy({false, true, false, false, false, false, false})
                          .resolve({61, 2}, 256);
    require(bool(configured.configuration), "profile/request search limits resolved");
    f.config = std::move(*configured.configuration);
    auto made = f.build(work);
    require(bool(made.session),
            "resolved requested limits, not disabled profile limits, reach solver");
    ready(*made.session);
    require(made.session->configuration().origins().search == ConfigurationOrigin::request,
            "session owns same effective configuration provenance");
    SearchRegistry ordinary;
    require(!f.builder()
                 .search(ordinary)
                 .buildSession(f.initial, f.terminal, {{22, 1}, {40, 1}, {41, 1}}, work, f.memory)
                 .session,
            "last registry setter selects actual family");
    for (bool flight : {false, true}) {
        Fixture profile(flight);
        WorkBudget setup(credits), planning(credits);
        const std::array<MovementCatalogueInput, 1> entries{{{"host.custom",
                                                              profile.choices[0].model->revision(),
                                                              profile.choices[0].model,
                                                              {100, profile.durations}}}};
        auto catalogue = MovementCatalogueBuilder().entries(entries).build(
            {70, 1}, {4, 128, 16, 1 << 20}, setup, profile.memory);
        require(bool(catalogue.catalogue), "host movement catalogue for native session");
        const std::array<std::string_view, 1> selected{"host.custom"};
        auto values = settings();
        auto config = NavigationConfigurationBuilder()
                          .common(values, {60, 1})
                          .requestPolicy({})
                          .movements(*catalogue.catalogue, selected, {71, 1})
                          .movementRequestPolicy({true, false, false})
                          .resolve({61, 1}, {256, {4, 128, 16, 1 << 20}}, setup, profile.memory);
        require(bool(config.configuration), "explicit native profile resolved");
        auto builder = NavigationBuilder()
                           .body({1}, profile.current)
                           .planning(profile.snapshot)
                           .configuration(*config.configuration)
                           .search(profile.registry);
        if (flight)
            builder.volume(profile.volume, profile.variants, {1 << 20, 1 << 20, 1024});
        else
            builder.ground(profile.mesh, profile.sampler, {8, 1}, {128, 1 << 20});
        auto session = builder.buildSession(profile.initial,
                                            profile.terminal,
                                            {{22, 1}, {40, 1}, {41, 1}},
                                            planning,
                                            profile.memory);
        require(bool(session.session),
                "same profile supplies generated movements without a parallel explicit list");
        auto mixed = builder.movements({}).buildSession(profile.initial,
                                                        profile.terminal,
                                                        {{22, 1}, {40, 1}, {41, 1}},
                                                        planning,
                                                        profile.memory);
        require(!mixed.session && mixed.problem.issue == NavigationIssue::invalidSettings,
                "profile and explicit choices cannot compete");
        MovementRequestOverrides disable{std::span<const std::string_view>{}, {}};
        auto empty = NavigationConfigurationBuilder()
                         .base(*config.configuration)
                         .movementRequest(disable, {72, 1})
                         .resolve({61, 2}, {256, {4, 128, 16, 1 << 20}}, setup, profile.memory);
        require(bool(empty.configuration), "explicit empty request selection");
        auto disabled = NavigationBuilder()
                            .body({1}, profile.current)
                            .planning(profile.snapshot)
                            .configuration(*empty.configuration)
                            .search(profile.registry);
        if (flight)
            disabled.volume(profile.volume, profile.variants, {1 << 20, 1 << 20, 1024});
        else
            disabled.ground(profile.mesh, profile.sampler, {8, 1}, {128, 1 << 20});
        WorkBudget noMoves(credits);
        auto none = disabled.buildSession(profile.initial,
                                          profile.terminal,
                                          {{23, 1}, {44, 1}, {45, 1}},
                                          noMoves,
                                          profile.memory);
        require(none.session && finish(*none.session).phase == NavigationSessionPhase::noPath,
                "empty profile is noPath, no implicit common activation");
        config.configuration.reset();
        catalogue.catalogue.reset();
        profile.durations = {0, 0};
        profile.choices[0].model.reset();
        ready(*session.session);
        require(session.session->configuration().hasMovements(),
                "session retains profile table and copied durations beyond setup");
    }
}
void ownership() {
    WorkBudget work(credits);
    std::unique_ptr<NavigationSession> session;
    std::shared_ptr<rgn_tests::TrackingResource> memory;
    std::weak_ptr<GroundMesh> mesh;
    std::weak_ptr<Sampler> sampler;
    std::weak_ptr<rgn_tests::BoxWorld> current, snapshot;
    {
        Fixture f(false);
        memory = f.storage;
        mesh = f.mesh;
        sampler = f.sampler;
        current = f.current;
        snapshot = f.snapshot;
        auto made = f.build(work);
        require(bool(made.session), "owned native source built");
        session = std::move(made.session);
    }
    require(!mesh.expired() && !sampler.expired() && !current.expired() && !snapshot.expired(),
            "session pins inputs beyond builder/config/registry");
    ready(*session);
    session.reset();
    require(mesh.expired() && sampler.expired() && current.expired() && snapshot.expired()
                && memory->live == 0,
            "native owners released before external PMR");
    struct AdvancedRoot {
        std::shared_ptr<Fixture> inputs;
        std::unique_ptr<MovementSource> source;
    };
    WorkBudget generation(credits), advancedWork(credits);
    auto root = std::make_shared<AdvancedRoot>();
    root->inputs = std::make_shared<Fixture>(false);
    auto& inputs = *root->inputs;
    const std::array anchors{inputs.initial, inputs.terminal};
    auto generated = buildGroundMovementSource(*inputs.mesh,
                                               *inputs.sampler,
                                               inputs.choices,
                                               {1},
                                               {8, 1},
                                               {128, 1 << 20},
                                               {22, 1},
                                               generation,
                                               inputs.memory,
                                               anchors);
    require(bool(generated.source), "advanced source uses same native generator");
    root->source = std::move(generated.source);
    std::shared_ptr<MovementSource> canonical(root, root->source.get());
    std::weak_ptr<Fixture> retained = root->inputs;
    auto advanced = NavigationBuilder()
                        .body({1}, inputs.current)
                        .planning(inputs.snapshot)
                        .configuration(inputs.config)
                        .search(inputs.registry)
                        .source(canonical, {0}, {1})
                        .buildSession(inputs.initial,
                                      inputs.terminal,
                                      {{22, 1}, {40, 1}, {41, 1}},
                                      advancedWork,
                                      inputs.memory);
    require(bool(advanced.session), "advanced owner/source anchors compose through same session");
    canonical.reset();
    root.reset();
    ready(*advanced.session);
    require(!retained.expired(), "advanced alias pins source dependencies");
    advanced.session.reset();
    require(retained.expired(), "advanced root ultimately released");
    Fixture f;
    WorkBudget first(credits), second(credits);
    auto a = f.build(first), b = f.build(second);
    require(a.session && b.session, "two sessions share inputs");
    ready(*a.session);
    ready(*b.session);
    const auto untouched = second.used();
    auto batch = f.changes({40, 1}, {40, 2});
    WorkBudget repair(credits);
    require(a.session->update(f.world(2, true), batch, {41, 2}, repair).accepted(),
            "one session updates independently");
    require(finish(*a.session).phase == NavigationSessionPhase::noPath
                && b.session->report().search.graph == SourceRevision{40, 1}
                && second.used() == untouched,
            "other session workspace/result/grant unchanged");
    a.session->cancel();
    require(b.session->report().phase == NavigationSessionPhase::ready,
            "cancellation is local, no coordination claimed");
    Fixture mutableView;
    WorkBudget old(credits), fresh(credits);
    auto stale = mutableView.build(old);
    ready(*stale.session);
    ++mutableView.snapshot->version.revision;
    auto changed = mutableView.changes({40, 1}, {40, 2});
    const auto rejected =
        stale.session->update(mutableView.world(2, false), changed, {41, 2}, fresh);
    require(!rejected.accepted() && rejected.search.status == IncrementalUpdateStatus::terminal
                && stale.session->report().search.search.status == SearchStatus::stale
                && !stale.session->prepared(),
            "owning a mutable host does not reconstruct its lost snapshot");
    auto borrowed = f.builder().body({1}, *f.current);
    require(
        !borrowed.buildSession(f.initial, f.terminal, {{22, 1}, {40, 1}, {41, 1}}, first, f.memory)
             .session,
        "borrowed current world is not an owner");
    std::shared_ptr<MovementWorld> emptyAlias(std::shared_ptr<MovementWorld>{}, f.current.get());
    require(!f.builder()
                 .body({1}, emptyAlias)
                 .buildSession(f.initial, f.terminal, {{22, 1}, {40, 1}, {41, 1}}, first, f.memory)
                 .session,
            "nonnull alias without owner refused");
    SearchRegistry staticRegistry;
    require(f.builder()
                    .search(staticRegistry)
                    .body({1}, emptyAlias)
                    .build(f.initial, f.terminal, {90, 1}, first, f.memory)
                    .problem.issue
                == NavigationIssue::invalidSettings,
            "static owned overload also rejects a nonnull alias without ownership");
    Fixture retirement;
    WorkBudget episode(credits), replacement(credits);
    bool retired = false;
    auto frozen = std::make_shared<RetiringWorld>(retirement.snapshot);
    auto transaction =
        retirement.builder().planning(frozen).buildSession(retirement.initial,
                                                           retirement.terminal,
                                                           {{22, 1}, {40, 1}, {41, 1}},
                                                           episode,
                                                           retirement.memory);
    require(bool(transaction.session), "retirement callback fixture");
    ready(*transaction.session);
    frozen->onDestroy = [owner = transaction.session.get(), &retired] {
        retired = true;
        owner->cancel();
    };
    frozen.reset();
    auto delta = retirement.changes({40, 1}, {40, 2});
    const auto committed =
        transaction.session->update(retirement.world(2, false), delta, {41, 2}, replacement);
    require(retired && committed.accepted() && committed.search.problem == SearchStatus::cancelled
                && committed.problem.issue == NavigationIssue::none
                && committed.search.work == replacement.used() && replacement.used() > 0
                && transaction.session->report().search.graph == SourceRevision{40, 2}
                && transaction.session->report().phase == NavigationSessionPhase::cancelled
                && !transaction.session->prepared(),
            "destructor cancellation AFTER commit cannot claim rollback to old graph/grant");
    WorkBudget stat(credits);
    std::unique_ptr<NavigationPlan> plan;
    std::shared_ptr<rgn_tests::TrackingResource> statMemory;
    {
        Fixture own(false);
        statMemory = own.storage;
        SearchRegistry registry;
        auto v = settings();
        v.strategy = searchAlgorithms::aStar;
        own.config = resolve(v);
        auto built = own.builder().search(registry).build(
            own.initial, own.terminal, {90, 1}, stat, own.memory);
        require(bool(built.plan), "owned overload also supports static plan");
        plan = std::move(built.plan);
    }
    for (unsigned i = 0; i < 10000 && plan->report().phase == NavigationPhase::planning; ++i)
        plan->advance(64);
    require(plan->report().phase == NavigationPhase::ready,
            "static owned plan survives input handles");
    plan.reset();
    require(statMemory->live == 0, "static ownership releases payload");
}
void authority() {
    Fixture f;
    auto planning = std::make_unique<WorkBudget>(credits);
    WorkBudget authority(credits), physics(credits);
    auto made = f.build(*planning);
    require(bool(made.session), "authority fixture");
    auto& s = *made.session;
    ready(s);
    Contacts contacts(true);
    ForceHost host(*f.current, contacts, {1}, f.initial, forceSettings(true));
    WorkContext context{physics, f.memory};
    require(s.admit({42, 1}, authority).status == NavigationAdmissionStatus::ready,
            "authority explicitly created");
    auto begin = s.propose(host.observe({1}, context), .125);
    require(begin && begin->command, "begin proposal");
    s.acknowledge(host.submit(*begin->command, context));
    auto moving = s.propose(host.observe({1}, context), .125);
    require(moving && moving->command, "advance proposal");
    const auto receipt = host.submit(*moving->command, context);
    require(receipt.status == ExecutionReceiptStatus::applied
                && host.snapshot().state.velocity != Vec3{},
            "actual effects before delayed receipt");
    const auto pending = *s.pending();
    const auto authorityWork = authority.used();
    auto batch = f.changes({40, 1}, {40, 2});
    auto repair = std::make_unique<WorkBudget>(credits);
    f.publish(2, true);
    require(s.update(f.world(2, true), batch, {41, 2}, *repair).accepted(),
            "planning repair with outstanding physical receipt");
    require(finish(s).phase == NavigationSessionPhase::noPath
                && s.pending()->sequence() == pending.sequence()
                && authority.used() == authorityWork,
            "repair leaves outstanding command/grant intact");
    s.acknowledge(
        {pending.execution(), pending.sequence(), ExecutionReceiptStatus::unknown, {}, {}});
    require(s.admit({42, 2}, *repair).status == NavigationAdmissionStatus::authorityUnresolved,
            "unknown receipt prevents replacement");
    s.cancel();
    planning.reset();
    repair.reset();
    require(s.pending() && host.snapshot().owner
                && s.execution()->phase == ExecutionPhase::awaitingReceipt,
            "cancel planning is not a physical stop");
    s.acknowledge(receipt);
    require(s.execution()->authority == ExecutionAuthority::owned,
            "applied stale receipt records real ownership");
    require(authority.consume(authority.limit() - authority.used()) && !authority.consume(1),
            "exhaust old execution grant deliberately");
    s.requestInterruption();
    run(s, host, context, ExecutionPhase::interrupted);
    require(authority.exhausted() && host.snapshot().state.velocity == Vec3{},
            "actual stop uses host physics, no renewed execution grant");
    // A prepared V1 route cannot be admitted against live V2, before any effects.
    Fixture stale;
    WorkBudget old(credits), admit(credits);
    auto rejected = stale.build(old);
    ready(*rejected.session);
    stale.publish(2, false);
    require(rejected.session->admit({43, 1}, admit).status == NavigationAdmissionStatus::refused
                && rejected.session->report().problem.issue == NavigationIssue::stale
                && !rejected.session->execution(),
            "stale preparation refused without authority");
    WorkBudget fresh(credits);
    auto next = stale.changes({40, 1}, {40, 2});
    require(rejected.session->update(stale.world(2, false), next, {41, 2}, fresh).accepted(),
            "explicit repair remains possible after stale physical admission refusal");
    ready(*rejected.session);
    Contacts support(true);
    ForceHost unmoved(*stale.current, support, {1}, stale.initial, forceSettings(true));
    WorkContext live{physics, stale.memory};
    require(rejected.session->admit({43, 2}, admit).status == NavigationAdmissionStatus::ready,
            "fresh prepared route admitted under explicit grant");
    auto command = rejected.session->propose(unmoved.observe({1}, live), .125);
    require(command && command->command, "fresh begin");
    rejected.session->acknowledge(unmoved.submit(*command->command, live));
    WorkBudget again(credits);
    auto stable = stale.changes({40, 2}, {40, 3});
    stale.publish(3, false);
    require(rejected.session->update(stale.world(3, false), stable, {41, 3}, again).accepted(),
            "repair while authority owns body");
    ready(*rejected.session);
    require(rejected.session->admit({43, 3}, again).status
                == NavigationAdmissionStatus::authorityUnresolved,
            "even a prepared new route cannot replace an owned authority");
    rejected.session->requestInterruption();
    run(*rejected.session, unmoved, live, ExecutionPhase::interrupted);
    WorkBudget newAuthority(credits);
    require(rejected.session->admit({43, 2}, newAuthority).status
                == NavigationAdmissionStatus::refused,
            "immediate execution identity reuse refused");
    require(rejected.session->admit({43, 3}, newAuthority).status
                == NavigationAdmissionStatus::ready,
            "resolved stop permits distinct new authority");
    run(*rejected.session, unmoved, live, ExecutionPhase::completed);
}
void resources() {
    Fixture reference;
    WorkBudget grant(credits);
    auto result = reference.build(grant);
    require(bool(result.session), "resource reference");
    ready(*result.session);
    const auto used = grant.used(), allocations = reference.memory.allocations;
    const auto r = result.session->report();
    {
        Fixture f;
        WorkBudget work(credits);
        QuotaResource capped(1 << 22, f.memory);
        auto made = f.builder().buildSession(
            f.initial, f.terminal, {{22, 1}, {40, 1}, {41, 1}}, work, capped);
        require(bool(made.session), "framed capped session");
        auto frame = made.session->advanceFrame({1, std::chrono::seconds(1)});
        require(frame.memory && frame.memory->limit == capped.limit()
                    && frame.memory->resident == capped.resident()
                    && frame.memory->peak == capped.peak() && capped.peak() > 0,
                "frame exposes actual allocation ceiling and usage");
        made.session->cancel();
        const auto cancelled = made.session->advanceFrame({1, std::chrono::seconds(1)});
        require(cancelled.stop == NavigationFrameStop::settled && !cancelled.steps
                    && made.session->report().phase == NavigationSessionPhase::cancelled,
                "cancelled frame never resumes");
    }
    require(r.search.search.statistics.peakBytes <= reference.config.values().search.maximumBytes
                && r.search.peakScratchBytes
                       <= reference.config.values().incremental->maximumScratchBytes
                && r.peakPathBytes <= reference.config.values().maximumPathBytes,
            "resolved resource caps reach actual owners");
    for (auto limit : {used, used - 1}) {
        Fixture f;
        WorkBudget work(limit);
        auto made = f.build(work);
        if (limit == used) {
            require(bool(made.session), "exact grant builds");
            require(framedFinish(*made.session, work, false).phase == NavigationSessionPhase::ready
                        && work.used() == limit,
                    "exact cumulative planning grant");
        } else {
            require(!made.session
                        || framedFinish(*made.session, work, false).phase
                               == NavigationSessionPhase::failed,
                    "one less credit never publishes sequence");
        }
    }
    for (unsigned cap = 0; cap < 5; ++cap) {
        Fixture f;
        auto v = settings();
        if (cap == 0)
            v.search.maximumStates = 0;
        if (cap == 1)
            v.search.maximumQueuedEntries = 0;
        if (cap == 2)
            v.search.maximumBytes = 0;
        if (cap == 3)
            v.maximumPathBytes = 0;
        if (cap == 4) {
            v.incremental->maximumScratchBytes = 0;
            f.snapshot->hook =
                [](auto&, auto&, WorkContext& context) -> std::optional<MovementBodyCheck> {
                try {
                    std::pmr::vector<int> scratch(&context.memory);
                    scratch.resize(1);
                } catch (const std::bad_alloc&) {}
                return {};
            };
        }
        f.config = resolve(v);
        WorkBudget work(credits);
        auto made = f.build(work);
        require(!made.session || finish(*made.session).phase == NavigationSessionPhase::failed,
                "configured zero caps do not grow");
    }
    Fixture f;
    auto v = settings();
    v.incremental->maximumChangedStates = 0;
    f.config = resolve(v);
    WorkBudget old(credits), update(credits);
    auto made = f.build(old);
    ready(*made.session);
    auto batch = f.changes({40, 1}, {40, 2});
    const auto refused = made.session->update(f.world(2, true), batch, {41, 2}, update);
    require(!refused.accepted() && refused.search.problem == SearchStatus::stateLimit
                && made.session->report().phase == NavigationSessionPhase::ready
                && made.session->report().search.graph == SourceRevision{40, 1}
                && update.used() == 0,
            "preflight refusal preserves old data and grant, no implicit growth");
    const auto restart = made.session->update(f.world(2, false), batch, {99, 1}, update);
    require(!restart.accepted() && restart.search.status == IncrementalUpdateStatus::requiresRestart
                && made.session->report().phase == NavigationSessionPhase::ready,
            "new request domain requires explicit restart");
    Fixture reentrant;
    WorkBudget episode(credits);
    auto nested = reentrant.build(episode);
    require(bool(nested.session), "reentrant fixture");
    reentrant.snapshot->hook = [&](auto&, auto&, auto&) -> std::optional<MovementBodyCheck> {
        nested.session->advance(1);
        return {};
    };
    require(finish(*nested.session).phase == NavigationSessionPhase::failed
                && !nested.session->prepared() && !nested.session->execution(),
            "ignored reentrance cannot publish prepared result or authority");
    Fixture changing(false);
    auto builder = changing.builder();
    SearchRegistry ordinary;
    changing.sampler->callback = [&] { builder.search(ordinary); };
    WorkBudget generation(credits);
    auto invalid = builder.buildSession(changing.initial,
                                        changing.terminal,
                                        {{22, 1}, {40, 1}, {41, 1}},
                                        generation,
                                        changing.memory);
    require(!invalid.session && invalid.problem.issue == NavigationIssue::invalidInput,
            "callback cannot replace registry/inputs during builder composition");
    // Allocation injection is PMR payload only; standard shared controls are
    // separately owned. Provider construction is excluded by taking a baseline.
    Fixture probe;
    const auto before = probe.memory.allocations;
    WorkBudget work(credits);
    auto built = probe.build(work);
    ready(*built.session);
    const auto count = probe.memory.allocations - before;
    for (std::size_t index = 0; index < count; ++index) {
        Fixture fault;
        const auto baseline = fault.memory.live;
        fault.memory.successfulLimit = fault.memory.allocations + index;
        WorkBudget budget(credits);
        auto rejected = fault.build(budget);
        require(!rejected.session
                    || finish(*rejected.session).phase == NavigationSessionPhase::failed,
                "PMR refusal never becomes success");
        rejected.session.reset();
        require(fault.memory.live == baseline,
                "failed session releases all new payload without retry");
    }
    std::printf(
        "session resources work=%llu pmr_allocations=%zu total_reference_allocations=%zu retained=%zu control=%zu\n",
        static_cast<unsigned long long>(used),
        count,
        allocations,
        r.search.search.statistics.residentBytes,
        r.controlBytes);
}
struct Departure {
    SearchState id;
    MovementState state;
    double end;
};
Departure departure(NavigationSession& session) {
    const auto* sequence = session.prepared();
    require(sequence && sequence->phases().size() > 1,
            "native route needs an intermediate canonical state");
    std::vector<SearchPathStep> path(session.report().search.search.pathSize);
    require(session.copyPath(path) == SearchCopyStatus::copied,
            "inspect canonical ID before admission");
    const auto& phase = sequence->phases().front();
    return {path[1].state, phase.candidate.request().terminal, phase.end};
}
void prefix(NavigationSession& session,
            ForceHost& host,
            WorkContext& context,
            const Departure& target) {
    for (unsigned n = 0; n < 1000 && session.execution()->elapsed < target.end; ++n) {
        auto command = session.propose(host.observe({1}, context), .125);
        require(command && command->command, "first phase force command");
        session.acknowledge(host.submit(*command->command, context));
    }
    require(host.snapshot().state == target.state,
            "force-applied prefix reaches exact canonical endpoint");
}
MovementObservation
confirmStop(NavigationSession& session, ForceHost& host, WorkContext& context, SearchState anchor) {
    const auto proposal = session.propose(host.observe({1}, context), .125);
    require(proposal && proposal->command
                && proposal->command->kind() == MovementCommandKind::interrupt,
            "the retained authority issues the physical stop");
    const auto command = *proposal->command;
    const auto pending = host.submit(command, context);
    require(pending.status == ExecutionReceiptStatus::unknown, "the stop is asynchronous");
    session.acknowledge(pending);
    WorkBudget denied(0);
    require(session.reanchorFromStop({host.snapshot(), anchor, {}}, {41, 2}, denied).search.status
                    == IncrementalUpdateStatus::busy
                && session.pending(),
            "a pending stop blocks planning from a supposed release");
    for (unsigned step = 0; step < 1000 && host.stopping(); ++step)
        host.safetyTick(.125, context);
    const auto stopped = host.snapshot();
    require(!stopped.owner && stopped.state.velocity == Vec3{},
            "the host really stopped and released");
    require(session.reanchorFromStop({stopped, anchor, {}}, {41, 2}, denied).search.status
                    == IncrementalUpdateStatus::busy
                && denied.used() == 0,
            "only an applied stop receipt resolves the previous authority");
    const auto receipt = host.reconcile(command.execution(), command.sequence(), context);
    const auto settled = session.acknowledge(receipt);
    require(settled && settled->event == ExecutionEvent::interrupted && !session.pending(),
            "the confirmed stop is available for planning");
    return stopped;
}
void stoppedCanonical() {
    for (const auto flight : {false, true}) {
        Fixture f(flight, true);
        auto options = settings();
        options.strategy = searchAlgorithms::dStarLite;
        f.config = resolve(options);
        WorkBudget initial(credits), authority(credits), physics(credits), repair(credits),
            replacement(credits);
        auto made = f.build(initial);
        require(bool(made.session), "native stop session");
        auto& session = *made.session;
        ready(session);
        const auto point = departure(session);
        Contacts contacts(flight);
        ForceHost host(*f.current, contacts, {1}, f.initial, forceSettings(flight));
        WorkContext live{physics, f.memory};
        require(session.admit({42, 1}, authority).committed, "initial authority");
        prefix(session, host, live, point);
        session.requestInterruption();
        const auto stopped = confirmStop(session, host, live, point.id);
        require(stopped.state == point.state, "the stopped state is canonical");
        auto old = stopped;
        --old.version;
        const auto refused = session.reanchorFromStop({old, point.id, {}}, {41, 2}, repair);
        require(!refused.accepted() && refused.problem.issue == NavigationIssue::stale
                    && repair.used() == 0,
                "an observation older than the stop cannot anchor a new search");
        const auto episode = session.report().search.episode;
        const auto moved = session.reanchorFromStop({stopped, point.id, {}}, {41, 2}, repair);
        require(moved.accepted() && session.report().search.episode == episode + 1
                    && session.report().search.graph == SourceRevision{40, 1},
                "stop-based reanchor retains the graph and admits a new episode");
        ready(session);
        require(session.prepared()->request().initial == stopped.state
                    && !session.report().stopConnectorCost,
                "the exact start needs no added movement");
        require(!session.admit({42, 1}, replacement).committed
                    && session.admit({42, 2}, replacement).committed,
                "the next authority has a new identity and an explicit grant");
        run(session, host, live, ExecutionPhase::completed);
        require(!host.snapshot().owner && host.snapshot().state == f.terminal,
                "canonical restart arrives");
        std::printf("stop canonical %s preflight=%llu planning=%llu execution=%llu\n",
                    flight ? "volume" : "ground",
                    (unsigned long long)moved.work,
                    (unsigned long long)repair.used(),
                    (unsigned long long)replacement.used());
    }
}
void stoppedConnector(bool reopened = false) {
    for (const auto flight : {false, true}) {
        Fixture f(flight, true);
        auto options = settings();
        options.strategy = searchAlgorithms::dStarLite;
        options.steering = SteeringSettings{.5, 1, 0, 1, 1, 65536};
        const std::array<double, 1> weights{0};
        options.following = NavigationFollowingSettings{
            {std::string(steeringAlgorithms::seek), 1, 1000, 8, 8, 32, 8, 128, 65536, {}, 2},
            weights,
            65536};
        WorkBudget setup(credits);
        auto config =
            NavigationConfigurationBuilder()
                .common(options, {60, 1})
                .requestPolicy({})
                .resolve({61, 1}, {128, {16, 1024, 64, 1 << 20}, 8, 65536}, setup, f.memory);
        require(bool(config.configuration), "recovery policy resolved under fixture limits");
        f.config = std::move(*config.configuration);
        WorkBudget initial(credits), authority(credits), physics(credits), revisionWork(credits),
            repair(credits), replacement(credits);
        auto made = f.build(initial);
        require(bool(made.session), "native connector session");
        auto& session = *made.session;
        ready(session);
        const auto point = departure(session);
        const auto baseControl = session.report().controlBytes;
        std::vector<SearchPathStep> path(session.report().search.search.pathSize);
        require(session.copyPath(path) == SearchCopyStatus::copied && path[2].action,
                "reference an outgoing canonical action");
        const std::array allowed{f.choices[0].model};
        const std::array<std::size_t, 1> fixed{1};
        Contacts contacts(flight);
        ForceHost host(*f.current, contacts, {1}, f.initial, forceSettings(flight));
        WorkContext live{physics, f.memory};
        require(session
                    .follow({42, 1},
                            {std::make_shared<SteeringRegistry>(),
                             {{62, 1}, session.prepared()->revision(), allowed, fixed},
                             {63, 1}},
                            authority)
                    .committed,
                "original authority enables the local guide policy");
        prefix(session, host, live, point);
        host.impulse({0, 0, .25});
        const auto blocked = session.propose(host.observe({1}, live), .125);
        require(blocked && !blocked->command && blocked->update.report.recoveryNeeded
                    && blocked->update.report.phase == ExecutionPhase::needsInterruption,
                "the mandatory junction refuses a local bridge after a lateral impulse");
        auto stopped = confirmStop(session, host, live, point.id);
        require(stopped.state != point.state, "physical braking stopped off the canonical graph");
        const auto noLink = session.reanchorFromStop({stopped, point.id, {}}, {41, 2}, repair);
        require(noLink.search.status == IncrementalUpdateStatus::requiresRestart
                    && !noLink.accepted(),
                "no connector means no projection into the graph");
        const SourceRevision request{41, reopened ? 3U : 2U};
        if (reopened) {
            f.publish(2, false);
            require(
                session
                    .update(f.world(2, false), f.changes({40, 1}, {40, 2}), {41, 2}, revisionWork)
                    .accepted(),
                "reopening adopts a newer snapshot while the body is free");
            ready(session);
            path.resize(session.report().search.search.pathSize);
            require(session.copyPath(path) == SearchCopyStatus::copied && path.size() > 2
                        && path[2].action,
                    "incident connector from the revised graph");
            const auto refuse = [&](MovementObservation input, std::optional<SearchAction> action) {
                const auto outcome =
                    session.reanchorFromStop({input, point.id, action}, request, repair);
                require(!outcome.accepted() && outcome.problem.issue == NavigationIssue::stale
                            && session.report().search.episode == 2,
                        "cross-epoch refusal preserves the reopened episode");
            };
            refuse(stopped, path[2].action);
            refuse(host.snapshot(), path[2].action);
            host.publishedScene(stopped.state.support, forceSettings(flight));
            stopped = host.observe({1}, live);
            auto changed = stopped;
            changed.state.velocity.x = .25;
            refuse(changed, path[2].action);
            refuse(stopped, {});
        }
        WorkBudget tiny(1);
        const auto shortGrant =
            session.reanchorFromStop({stopped, point.id, path[2].action}, request, tiny);
        require(!shortGrant.accepted() && shortGrant.problem.issue == NavigationIssue::workLimit,
                "bounded preflight refuses without moving the search start");
        for (const auto status : {MovementStatus::refused, MovementStatus::missingData}) {
            f.current->hook = [&](const MovementCandidate& candidate,
                                  MovementTrajectory&,
                                  WorkContext&) -> std::optional<MovementBodyCheck> {
                if (candidate.request().initial == stopped.state)
                    return f.current->answer(status,
                                             status == MovementStatus::refused
                                                 ? MovementRefusal::collision
                                                 : MovementRefusal::none);
                return {};
            };
            const auto refused =
                session.reanchorFromStop({stopped, point.id, path[2].action}, request, repair);
            require(!refused.accepted() && session.report().initial != point.id
                        && (status == MovementStatus::refused
                                ? refused.problem.refusal == MovementRefusal::collision
                                : refused.search.problem == SearchStatus::missingData),
                    "a collision or missing coverage cannot alter the canonical departure");
        }
        f.current->hook = {};
        const auto moved =
            session.reanchorFromStop({stopped, point.id, path[2].action}, request, repair);
        require(moved.accepted(), "physically prepared connector attaches the off-graph stop");
        const auto departureBytes = session.report().controlBytes - baseControl;
        require(departureBytes > 0, "opt-in departure control is reported");
        ready(session);
        const auto* prepared = session.prepared();
        require(prepared->request().initial == stopped.state
                    && prepared->phases().front().candidate.request().terminal == point.state
                    && session.report().stopConnectorCost
                           == prepared->phases().front().candidate.program().cost
                    && prepared->cost() > session.report().search.search.cost,
                "physical prefix remains explicit and the search objective remains canonical");
        require(session.admit({42, 2}, replacement).committed
                    && session.report().controlBytes == baseControl,
                "one new authority owns prefix and suffix");
        run(session, host, live, ExecutionPhase::completed);
        require(!host.snapshot().owner && host.snapshot().state == f.terminal,
                "restart physically executes the connector and arrives");
        std::printf(
            "stop connector %s preflight=%llu planning=%llu execution=%llu departure_bytes=%zu\n",
            flight ? "volume" : "ground",
            (unsigned long long)moved.work,
            (unsigned long long)repair.used(),
            (unsigned long long)replacement.used(),
            departureBytes);
    }
}
void stoppedRefresh() {
    Fixture f(false);
    WorkBudget initial(credits), authority(credits), physics(credits), repair(credits),
        replacement(credits);
    auto made = f.build(initial);
    require(bool(made.session), "same-start fixture");
    auto& session = *made.session;
    ready(session);
    const auto anchor = session.report().initial;
    Contacts contacts(false);
    ForceHost host(*f.current, contacts, {1}, f.initial, forceSettings(false));
    WorkContext live{physics, f.memory};
    require(!session.reanchorFromStop({host.snapshot(), anchor, {}}, {41, 2}, repair).accepted(),
            "an unowned body alone is not a confirmed stop");
    require(session.admit({42, 1}, authority).committed, "initial same-start authority");
    const auto begin = session.propose(host.observe({1}, live), .125);
    require(begin && begin->command, "authority begins without displacement");
    session.acknowledge(host.submit(*begin->command, live));
    session.requestInterruption();
    const auto stopped = confirmStop(session, host, live, anchor);
    require(stopped.state == f.initial, "same canonical start");
    require(session.reanchorFromStop({stopped, anchor, {}}, {41, 2}, repair).accepted(),
            "fixed-start LPA refreshes its episode without rebuilding the graph");
    ready(session);
    require(session.admit({42, 2}, replacement).committed,
            "new admission binds the stopped observation");
    auto old = stopped;
    --old.version;
    const auto refused = session.propose(old, .125);
    require(refused && !refused->command
                && refused->update.report.problem.issue == ExecutionIssue::staleObservation
                && !host.snapshot().owner,
            "a stale observation cannot begin an already prepared restart");
}
void mobileNative(std::string_view strategy = searchAlgorithms::dStarLite) {
    for (bool combined : {false, true})
        for (bool flight : {false, true}) {
            Fixture f(flight, true);
            auto options = settings();
            options.strategy = strategy;
            f.config = resolve(options);
            WorkBudget planning(credits), execution(credits), physics(credits), move(credits),
                block(credits), reopen(credits), nextExecution(credits);
            auto made = f.build(planning);
            require(bool(made.session), "mobile native builder");
            auto& s = *made.session;
            ready(s);
            const auto point = departure(s);
            Contacts contacts(flight);
            ForceHost host(*f.current, contacts, {1}, f.initial, forceSettings(flight));
            WorkContext live{physics, f.memory};
            require(s.admit({42, 1}, execution).status == NavigationAdmissionStatus::ready,
                    "initial native authority");
            prefix(s, host, live, point);
            require(host.snapshot().state != f.initial,
                    "actual force integration changes departure");
            s.requestInterruption();
            run(s, host, live, ExecutionPhase::interrupted);
            require(host.snapshot().state == point.state,
                    "observed stop retains EXACT full canonical state without projection");
            if (!combined) {
                const auto moved = s.reanchor(point.id, {41, 2}, move);
                require(moved.accepted() && moved.work == move.used()
                            && moved.work > moved.search.work
                            && s.report().search.graph == SourceRevision{40, 1},
                        "same-snapshot reanchor adopts request/grant");
                ready(s);
                require(s.prepared()->request().initial == point.state,
                        "common preparation starts at canonical physical state");
            }
            auto frozen = f.world(2, false);
            frozen->obstacles.push_back(rgn_tests::box({6.5, -1, .5}, {7.5, 9, 1.5}));
            f.current->version = frozen->version;
            f.current->obstacles = frozen->obstacles;
            auto changes = f.changes({40, 1}, {40, 2});
            auto changed = s.update(frozen, changes, point.id, {41, combined ? 2ULL : 3ULL}, block);
            require(changed.accepted() && s.report().initial == point.id
                        && finish(s).phase == NavigationSessionPhase::noPath,
                    "combined complete update/departure finds blocked destination");
            f.publish(3, false);
            auto opened = f.changes({40, 2}, {40, 3});
            require(s.update(f.world(3, false), opened, {41, combined ? 3ULL : 4ULL}, reopen)
                        .accepted(),
                    "fixed overload preserves new departure on reopen");
            ready(s);
            require(s.prepared()->request().initial == point.state
                        && s.report().initial == point.id,
                    "repaired physical suffix uses new ID/full state");
            require(s.admit({42, 2}, nextExecution).status == NavigationAdmissionStatus::ready,
                    "distinct replacement after resolved old authority");
            run(s, host, live, ExecutionPhase::completed);
            require((host.snapshot().state.position - f.terminal.position).length() <= 1e-6
                        && !host.snapshot().owner,
                    "repaired native suffix actually arrives");
            std::printf("mobile %s %s id=%llu move=%llu block=%llu reopen=%llu steps=%llu\n",
                        flight ? "Volume" : "Ground",
                        combined ? "combined" : "same-world",
                        (unsigned long long)point.id.value,
                        (unsigned long long)move.used(),
                        (unsigned long long)block.used(),
                        (unsigned long long)reopen.used(),
                        (unsigned long long)host.physicsSteps);
        }
}
struct Chain final : MovementSource {
    SourceRevision version{22, 1};
    std::function<void(WorkContext&)> onState;
    std::function<void()> onDescribe;
    double duration{2};
    std::array<MovementState, 3> states{
        {{{0, 2, 0}, {}, {}, 0}, {{2, 2, 0}, {.5, 0, 0}, {}, 0}, {{4, 2, 0}, {}, {}, 0}}};
    std::shared_ptr<const MovementModel> model =
        MovementBuilder()
            .kinematics({100, 100, 100, 10}, MovementMetric::spatial)
            .objective({1, 0, 0})
            .contacts(MovementContact::endpointSupport, EndpointSupport::forbidden)
            .velocityTransfer({})
            .controlAcceleration(100)
            .build({20, 1})
            .model;
    SourceRevision revision() const noexcept override {
        return version;
    }
    MovementNodeResult state(SearchState id, WorkContext& c) override {
        if (onState)
            onState(c);
        if (!c.work.consume(1))
            return {SearchSourceStatus::workLimit, {}};
        return id.value < states.size()
                   ? MovementNodeResult{SearchSourceStatus::ready, states[id.value]}
                   : MovementNodeResult{SearchSourceStatus::invalid, {}};
    }
    MovementLookup describe(SearchAction id, WorkContext& c) override {
        if (!c.work.consume(1))
            return {SearchSourceStatus::workLimit, {}};
        if (onDescribe)
            onDescribe();
        if (id.value >= 2)
            return {SearchSourceStatus::invalid, {}};
        return {SearchSourceStatus::ready,
                MovementTransition{{id.value},
                                   {id.value + 1},
                                   id,
                                   model,
                                   {states[id.value], states[id.value + 1], {1}, duration}}};
    }
    SearchSourceStatus
    expand(SearchState id, MovementTransitionSink& sink, WorkContext& c) override {
        if (id.value >= 2)
            return SearchSourceStatus::ready;
        auto edge = describe({id.value}, c);
        if (edge.status != SearchSourceStatus::ready)
            return edge.status;
        static_cast<void>(sink.offer(*edge.transition));
        return SearchSourceStatus::ready;
    }
    SearchSourceStatus
    incoming(SearchState id, MovementTransitionSink& sink, WorkContext& c) override {
        if (id.value == 0 || id.value >= 3)
            return SearchSourceStatus::ready;
        auto edge = describe({id.value - 1}, c);
        if (edge.status != SearchSourceStatus::ready)
            return edge.status;
        static_cast<void>(sink.offer(*edge.transition));
        return SearchSourceStatus::ready;
    }
    SearchPresence presence(SearchState id, WorkContext&) override {
        return {SearchSourceStatus::ready, id.value < 3};
    }
};
struct MobileFixture {
    rgn_tests::TrackingResource memory;
    std::shared_ptr<Chain> source = std::make_shared<Chain>();
    std::shared_ptr<rgn_tests::BoxWorld> current = std::make_shared<rgn_tests::BoxWorld>(),
                                         snapshot = std::make_shared<rgn_tests::BoxWorld>();
    IncrementalSearchRegistry registry;
    NavigationConfiguration config;
    explicit MobileFixture(std::string_view key = searchAlgorithms::dStarLite)
        : config([&] {
              auto v = settings();
              v.strategy = key;
              return resolve(v);
          }()) {}
    NavigationSessionBuild build(WorkBudget& work) {
        return NavigationBuilder()
            .body({1}, current)
            .planning(snapshot)
            .configuration(config)
            .search(registry)
            .source(source, {0}, {2})
            .buildSession(
                source->states[0], source->states[2], {{22, 1}, {40, 1}, {41, 1}}, work, memory);
    }
    SearchChangeSet changes() {
        WorkBudget work(credits);
        const std::array<SearchState, 3> ids{{{0}, {1}, {2}}};
        auto made = SearchChangeSetBuilder().states(ids).build(
            {40, 1}, {40, 2}, {3, 1 << 20}, work, memory);
        require(bool(made.changes), "mobile complete batch");
        return *made.changes;
    }
};
void staleStoppedConnector() {
    enum class Edit {
        state,
        description,
        validation
    };
    for (const auto stage : {Edit::state, Edit::description, Edit::validation}) {
        MobileFixture f;
        WorkBudget planning(credits), execution(credits), physics(credits), repair(credits);
        auto made = f.build(planning);
        require(bool(made.session), "host-source stop connector session");
        auto& session = *made.session;
        ready(session);
        const auto point = departure(session);
        Contacts contacts(true);
        ForceHost host(*f.current, contacts, {1}, f.source->states.front(), forceSettings(true));
        WorkContext live{physics, f.memory};
        require(session.admit({42, 1}, execution).committed, "host-source initial authority");
        prefix(session, host, live, point);
        session.requestInterruption();
        const auto stopped = confirmStop(session, host, live, point.id);
        require(stopped.state != point.state, "stopping with velocity needs a physical connector");
        const auto* authority = session.currentAuthority();
        const auto* prepared = session.prepared();
        const auto before = session.report();
        const auto executionWork = execution.used();
        unsigned descriptions = 0, validations = 0;
        const auto edit = [&] { f.current->version.revision = stopped.source.revision + 1; };
        f.source->onDescribe = [&] {
            ++descriptions;
            if (stage == Edit::description)
                edit();
        };
        if (stage == Edit::state)
            f.source->onState = [&](WorkContext&) { edit(); };
        f.current->hook = [&](const MovementCandidate&,
                              MovementTrajectory&,
                              WorkContext&) -> std::optional<MovementBodyCheck> {
            ++validations;
            if (stage == Edit::validation)
                edit();
            return {};
        };
        const auto result =
            session.reanchorFromStop({stopped, point.id, SearchAction{1}}, {41, 2}, repair);
        require(validations == static_cast<unsigned>(stage == Edit::validation),
                "a stale stopped observation must never reach live validation");
        require(descriptions == static_cast<unsigned>(stage != Edit::state)
                    && f.current->revision() != stopped.source,
                "stop before the next operation when source resolution changes the live revision");
        require(!result.accepted() && !result.committed
                    && result.search.status == IncrementalUpdateStatus::invalidUpdate
                    && result.search.problem == SearchStatus::stale
                    && result.problem.issue == NavigationIssue::stale,
                "a live revision change is a refusal of the departure");
        const auto after = session.report();
        require(after.search.episode == before.search.episode
                    && after.search.search.revision == before.search.search.revision
                    && after.initial == before.initial && after.phase == before.phase
                    && session.prepared() == prepared && session.currentAuthority() == authority
                    && session.stopped() && !session.pending() && execution.used() == executionWork
                    && result.work == repair.used() && result.work > 0,
                "the refusal preserves the prior plan and confirmed stop and charges visited work");
    }
}
void mobileIdentities() {
    MobileFixture f;
    for (auto& state : f.source->states)
        state.hostState = 7;
    for (auto world : {f.current, f.snapshot}) {
        // This test host explicitly supports flag 7 for these endpoint-only
        // primitives. Retain the existing body and complete swept geometry
        // validator; the ordinary development host supports only flag 0.
        world->hook = [body =
                           world.get()](const MovementCandidate& candidate,
                                        MovementTrajectory& path,
                                        WorkContext& context) -> std::optional<MovementBodyCheck> {
            if (candidate.request().initial.hostState != 7
                || candidate.request().terminal.hostState != 7)
                return body->answer(MovementStatus::unsupported, MovementRefusal::capability);
            return body->validateActual(candidate.request().body, path, context);
        };
    }
    WorkBudget initial(credits), move(credits), bad(credits);
    auto built = f.build(initial);
    auto& s = *built.session;
    ready(s);
    const auto epoch = s.report().search.episode, oldWork = initial.used();
    require(!s.reanchor({99}, {41, 2}, bad).accepted()
                && s.report().phase == NavigationSessionPhase::ready
                && s.report().search.episode == epoch,
            "absent ID preserves old data, not fake canonical projection");
    require(!s.reanchor({1}, {99, 2}, bad).accepted() && !s.reanchor({1}, {41, 1}, bad).accepted(),
            "domain and request revision refused");
    require(s.reanchor({0}, {41, 2}, bad).search.status == IncrementalUpdateStatus::invalidUpdate,
            "no-op cannot renew a planning grant");
    const auto changed = s.reanchor({1}, {41, 2}, move);
    require(changed.accepted() && changed.work == move.used() && changed.work > changed.search.work,
            "same graph commit separates canonical resolution from solver work");
    ready(s);
    require(initial.used() == oldWork && s.report().search.episode == epoch + 1
                && s.report().initial == SearchState{1}
                && s.prepared()->request().initial == f.source->states[1]
                && s.prepared()->request().initial.velocity == Vec3{.5, 0, 0}
                && s.prepared()->request().initial.hostState == 7,
            "new grant/ID preserves full velocity/host state");
    WorkBudget execution(credits), physics(credits);
    require(s.admit({42, 1}, execution).status == NavigationAdmissionStatus::ready,
            "ready proposal admits an authority object");
    Contacts contacts(true);
    ForceHost unmoved(*f.current, contacts, {1}, f.source->states[0], forceSettings(true));
    WorkContext live{physics, f.memory};
    const auto rejected = s.propose(unmoved.observe({1}, live), .125);
    require(rejected && !rejected->command && s.execution()->phase == ExecutionPhase::failed
                && unmoved.physicsSteps == 0,
            "actual noncanonical observation fails without any physical command");
    MobileFixture fixed(searchAlgorithms::lpaStar);
    WorkBudget a(credits), b(credits);
    auto lpa = fixed.build(a);
    ready(*lpa.session);
    require(lpa.session->reanchor({1}, {41, 2}, b).search.status
                == IncrementalUpdateStatus::requiresRestart,
            "fixed-start strategy is not identified by string or silently restarted");
    struct Fixed final : IncrementalSearchSession {
        std::unique_ptr<IncrementalSearchSession> inner;
        std::shared_ptr<std::function<void()>> onReport;
        Fixed(std::unique_ptr<IncrementalSearchSession> value,
              std::shared_ptr<std::function<void()>> hook)
            : inner(std::move(value)), onReport(std::move(hook)) {}
        IncrementalSearchReport report() const noexcept override {
            if (*onReport)
                (*onReport)();
            return inner->report();
        }
        IncrementalSearchReport advance(std::uint64_t n) override {
            const auto result = inner->advance(n);
            if (result.search.status == SearchStatus::found)
                std::this_thread::sleep_for(std::chrono::milliseconds(6));
            return result;
        }
        IncrementalSearchUpdate update(std::shared_ptr<const RevisableSearchGraph> g,
                                       const SearchChangeSet& batch,
                                       IncrementalSearchRequest r,
                                       WorkBudget& w) override {
            return inner->update(std::move(g), batch, r, w);
        }
        void cancel() noexcept override {
            inner->cancel();
        }
        SearchCopyStatus copyPath(std::span<SearchPathStep> out) noexcept override {
            return inner->copyPath(out);
        }
    };
    MobileFixture extension("host.fixed");
    WorkBudget ext(credits), unsupported(credits);
    auto onReport = std::make_shared<std::function<void()>>();
    require(
        extension.registry.add(
            "host.fixed",
            [onReport](auto graph, auto request, auto limits, auto& work, auto& memory) {
                auto inner = IncrementalSearchRegistry().create(
                    searchAlgorithms::dStarLite, std::move(graph), request, limits, work, memory);
                return std::make_unique<Fixed>(std::move(inner.session), onReport);
            }),
        "host extension registered without key-based capability policy");
    auto custom = extension.build(ext);
    NavigationFrameReport deferred;
    for (unsigned n = 0; n < 100 && !deferred.validationPending; ++n)
        deferred = custom.session->advanceFrame({64, std::chrono::milliseconds(2)});
    require(deferred.validationPending && deferred.overran() && !custom.session->prepared()
                && custom.session->report().phase == NavigationSessionPhase::planning,
            "late solver retains its answer without publication");
    const auto paused = custom.session->advanceFrame({64, std::chrono::nanoseconds::zero()});
    require(paused.validationPending && !paused.steps && paused.workUsed == deferred.workUsed,
            "paused validation retains the prior grant");
    const auto resumed = custom.session->advanceFrame({1, std::chrono::seconds(1)});
    require(resumed.stop == NavigationFrameStop::settled && !resumed.validationPending
                && !resumed.preparation.credits && resumed.validation.credits
                && custom.session->prepared(),
            "validation resumes without rerunning the solver");
    require(custom.session->reanchor({1}, {41, 2}, unsupported).search.status
                    == IncrementalUpdateStatus::requiresRestart
                && custom.session->report().initial == SearchState{0},
            "extension default explicitly refuses unsupported capability");
    *onReport = [&] { custom.session->cancel(); };
    const auto cancelled = custom.session->reanchor({1}, {41, 3}, unsupported);
    require(!cancelled.accepted()
                && custom.session->report().phase == NavigationSessionPhase::cancelled,
            "extension report callback cannot retire its own query mid-call");
    MobileFixture stale;
    WorkBudget c(credits), d(credits);
    auto lost = stale.build(c);
    ready(*lost.session);
    ++stale.snapshot->version.revision;
    require(!lost.session->reanchor({1}, {41, 2}, d).accepted()
                && lost.session->report().phase == NavigationSessionPhase::failed,
            "lost snapshot is terminal rather than reusable old data");
    MobileFixture mutation;
    WorkBudget e(credits), h(credits);
    auto racing = mutation.build(e);
    ready(*racing.session);
    mutation.source->onState = [&](WorkContext&) { ++mutation.snapshot->version.revision; };
    const auto invalidated = racing.session->reanchor({1}, {41, 2}, h);
    require(!invalidated.accepted()
                && invalidated.search.status == IncrementalUpdateStatus::terminal
                && racing.session->report().phase == NavigationSessionPhase::failed
                && !racing.session->prepared(),
            "snapshot lost DURING canonical resolution invalidates old publication");
}
void mobileResources() {
    std::size_t allocations{};
    std::uint64_t used{};
    {
        MobileFixture f;
        WorkBudget a(credits), b(credits);
        auto s = f.build(a);
        ready(*s.session);
        f.source->onState = [](WorkContext& c) {
            void* p = c.memory.allocate(64);
            c.memory.deallocate(p, 64);
        };
        const auto before = f.memory.allocations;
        require(s.session->reanchor({1}, {41, 2}, b).accepted(),
                "mobile resource reference commits");
        ready(*s.session);
        allocations = f.memory.allocations - before;
        used = b.used();
        require(s.session->report().peakUpdateBytes == 64,
                "canonical resolution scratch peak observed separately");
        std::printf("mobile resources work=%llu allocations=%zu preflight_peak=%zu control=%zu\n",
                    (unsigned long long)used,
                    allocations,
                    s.session->report().peakUpdateBytes,
                    s.session->report().controlBytes);
    }
    for (std::size_t i = 0; i < allocations; ++i) {
        MobileFixture f;
        WorkBudget a(credits), b(credits);
        auto s = f.build(a);
        ready(*s.session);
        f.source->onState = [](WorkContext& c) {
            void* p = c.memory.allocate(64);
            c.memory.deallocate(p, 64);
        };
        f.memory.successfulLimit = f.memory.allocations + i;
        const auto changed = s.session->reanchor({1}, {41, 2}, b);
        if (changed.accepted())
            require(finish(*s.session).phase != NavigationSessionPhase::ready,
                    "post-commit allocation failure never publishes a prepared suffix");
        else
            require(s.session->report().phase == NavigationSessionPhase::ready
                        && s.session->report().initial == SearchState{0},
                    "preflight allocation refusal preserves former data");
        s.session.reset();
        require(f.memory.live == 0, "mobile failed workspace fully released");
    }
    for (auto grant : {used, used - 1}) {
        MobileFixture f;
        WorkBudget a(credits), b(grant);
        auto s = f.build(a);
        ready(*s.session);
        f.source->onState = [](WorkContext& c) {
            void* p = c.memory.allocate(64);
            c.memory.deallocate(p, 64);
        };
        const auto changed = s.session->reanchor({1}, {41, 2}, b);
        require(changed.accepted(), "repair reference grant commits before advance");
        const auto result = finish(*s.session);
        require((result.phase == NavigationSessionPhase::ready) == (grant == used),
                "exact grant vs one credit fewer, no retry or growth");
    }
    {
        MobileFixture f;
        WorkBudget a(credits), b(credits);
        auto s = f.build(a);
        ready(*s.session);
        const auto old = s.session->report().search.episode;
        f.source->onState = [&](WorkContext& c) {
            static_cast<void>(
                c.memory.allocate(f.config.values().incremental->maximumScratchBytes + 1));
        };
        auto refused = s.session->reanchor({1}, {41, 2}, b);
        require(!refused.accepted() && refused.problem.issue == NavigationIssue::memoryLimit
                    && s.session->report().search.episode == old,
                "preflight quota refusal retains old episode");
    }
    {
        MobileFixture f;
        WorkBudget a(credits), b(0);
        auto s = f.build(a);
        ready(*s.session);
        require(s.session->reanchor({1}, {41, 2}, b).search.problem == SearchStatus::workLimit
                    && s.session->report().phase == NavigationSessionPhase::ready,
                "zero new grant refuses before adoption");
    }
    {
        MobileFixture f;
        WorkBudget a(credits), b(credits);
        auto s = f.build(a);
        ready(*s.session);
        f.source->onState = [&](WorkContext&) { s.session->cancel(); };
        auto result = s.session->reanchor({1}, {41, 2}, b);
        require(!result.accepted()
                    && s.session->report().phase == NavigationSessionPhase::cancelled,
                "preflight callback cancellation never commits");
    }
    {
        MobileFixture f;
        WorkBudget a(credits), b(credits);
        auto s = f.build(a);
        ready(*s.session);
        f.source->onState = [&](WorkContext&) { s.session->reanchor({2}, {41, 3}, b); };
        const auto result = s.session->reanchor({1}, {41, 2}, b);
        require(!result.accepted() && result.search.status == IncrementalUpdateStatus::terminal
                    && s.session->report().initial == SearchState{0},
                "reentrant mutation latches failure before either start can be committed");
    }
}
void mobileAuthority() {
    MobileFixture f;
    WorkBudget a(credits), move(credits), execution(credits), physics(credits),
        replacement(credits);
    auto s = f.build(a);
    ready(*s.session);
    Contacts contacts(true);
    ForceHost host(*f.current, contacts, {1}, f.source->states[0], forceSettings(true));
    WorkContext live{physics, f.memory};
    require(s.session->admit({42, 1}, execution).status == NavigationAdmissionStatus::ready,
            "old movement authority");
    auto command = s.session->propose(host.observe({1}, live), .125);
    s.session->acknowledge(host.submit(*command->command, live));
    command = s.session->propose(host.observe({1}, live), .125);
    const auto receipt = host.submit(*command->command, live);
    const auto pending = *s.session->pending();
    const auto work = execution.used();
    require(s.session->reanchor({1}, {41, 2}, move).accepted(),
            "mobile planning can commit with applied effect receipt unresolved");
    ready(*s.session);
    require(s.session->pending()->sequence() == pending.sequence() && execution.used() == work
                && host.snapshot().owner,
            "repair preserves old execution command/owner/grant");
    s.session->acknowledge(
        {pending.execution(), pending.sequence(), ExecutionReceiptStatus::unknown, {}, {}});
    require(s.session->admit({42, 2}, replacement).status
                == NavigationAdmissionStatus::authorityUnresolved,
            "ready suffix cannot replace unknown authority");
    s.session->acknowledge(receipt);
    s.session->requestInterruption();
    run(*s.session, host, live, ExecutionPhase::interrupted);
    require(!host.snapshot().owner && host.snapshot().state.velocity == Vec3{},
            "original authority actually brakes and releases");
    require(s.session->admit({42, 2}, replacement).status == NavigationAdmissionStatus::ready,
            "resolved authority allows a distinct proposal");
    const auto wrong = s.session->propose(host.observe({1}, live), .125);
    require(wrong && !wrong->command,
            "off-canonical stopped body cannot be teleported into ready suffix");
}
void mobileComposition() {
    MobileFixture f;
    WorkBudget a(credits), b(credits), c(credits);
    auto first = f.build(a), second = f.build(b);
    ready(*first.session);
    ready(*second.session);
    const auto untouched = b.used();
    require(first.session->reanchor({1}, {41, 2}, c).accepted(),
            "one shared-source session moves independently");
    ready(*first.session);
    require(second.session->report().initial == SearchState{0}
                && second.session->report().search.episode == 1 && b.used() == untouched,
            "another session retains its state/grant");
    auto delta = f.changes();
    WorkBudget d(credits), e(credits);
    // A different immutable epoch, without changing the source's semantic IDs.
    auto world = std::make_shared<rgn_tests::BoxWorld>();
    world->version = {7, 2};
    auto next = std::make_shared<RetiringWorld>(world);
    f.current->version = {7, 2};
    require(first.session->update(next, delta, {1}, {41, 3}, d).accepted()
                && second.session->update(next, delta, {1}, {41, 2}, e).accepted(),
            "same complete batch/world shared with per-session departure and grants");
    ready(*first.session);
    ready(*second.session);
    first.session->cancel();
    require(second.session->report().phase == NavigationSessionPhase::ready,
            "planning cancellation remains local");
    MobileFixture retirement;
    WorkBudget old(credits), replace(credits);
    auto frozen = std::make_shared<RetiringWorld>(retirement.snapshot);
    auto session = NavigationBuilder()
                       .body({1}, retirement.current)
                       .planning(frozen)
                       .configuration(retirement.config)
                       .search(retirement.registry)
                       .source(retirement.source, {0}, {2})
                       .buildSession(retirement.source->states[0],
                                     retirement.source->states[2],
                                     {{22, 1}, {40, 1}, {41, 1}},
                                     old,
                                     retirement.memory);
    ready(*session.session);
    frozen->onDestroy = [&] { session.session->cancel(); };
    frozen.reset();
    auto changes = retirement.changes();
    auto result = session.session->update(world, changes, {1}, {41, 2}, replace);
    require(result.accepted() && result.search.problem == SearchStatus::cancelled
                && session.session->report().initial == SearchState{1}
                && session.session->report().search.episode == 2
                && session.session->report().phase == NavigationSessionPhase::cancelled,
            "post-commit owner retirement adopts canonical start before cancellation");
}
NavigationProfile agentProfile(Fixture& fixture, bool repair = true, bool following = false) {
    WorkBudget setup(credits);
    const std::array<MovementCatalogueInput, 1> entries{{{"host.custom",
                                                          fixture.choices[0].model->revision(),
                                                          fixture.choices[0].model,
                                                          {100, fixture.durations}}}};
    auto catalogue = MovementCatalogueBuilder().entries(entries).build(
        {70, 1}, {4, 128, 16, 1 << 20}, setup, fixture.memory);
    require(bool(catalogue.catalogue), "agent catalogue");
    const std::array<std::string_view, 1> selected{"host.custom"};
    auto values = settings();
    values.strategy = searchAlgorithms::aStar;
    values.incremental.reset();
    static const std::array<double, 1> guideOnly{0};
    if (following) {
        values.steering = SteeringSettings{.5, 100, 0, 100, 1, 65536};
        values.following = NavigationFollowingSettings{
            {std::string(steeringAlgorithms::seek), 1, 1000, 8, 8, 32, 8, 128, 65536},
            guideOnly,
            65536};
    }
    auto config =
        NavigationConfigurationBuilder()
            .common(values, {60, 1})
            .requestPolicy({.strategy = true, .incremental = true})
            .movements(*catalogue.catalogue, selected, {71, 1})
            .movementRequestPolicy({})
            .resolve({61, 1}, {256, {4, 128, 16, 1 << 20}, 8, 65536}, setup, fixture.memory);
    require(bool(config.configuration), "agent primary profile");
    NavigationProfileBuilder builder;
    builder.configuration(*config.configuration);
    if (repair)
        builder.repair({std::string(searchAlgorithms::lpaStar), {1 << 20, 128}, {62, 1}});
    auto result = builder.build({256, {4, 128, 16, 1 << 20}, 8, 65536}, setup, fixture.memory);
    require(bool(result.profile), "agent main/repair snapshots");
    return std::move(*result.profile);
}
NavigationBuilder agentBuilder(Fixture& fixture) {
    NavigationBuilder builder;
    if (fixture.flight)
        builder.volume(fixture.volume, fixture.variants, {1 << 20, 1 << 20, 1024});
    else
        builder.ground(fixture.mesh, fixture.sampler, {8, 1}, {128, 1 << 20});
    return builder;
}
AgentPlanRequest agentRequest(Fixture& fixture, bool session) {
    auto request = agent({1})
                       .usingProfile(agentProfile(fixture))
                       .in(fixture.current)
                       .from(fixture.initial)
                       .goal(fixture.terminal);
    if (session)
        request.planning(fixture.snapshot);
    return request;
}
void finish(NavigationPlan& plan) {
    for (unsigned step = 0; step < 10000; ++step) {
        const auto report = plan.advance(64);
        if (report.phase != NavigationPhase::planning) {
            require(report.phase == NavigationPhase::ready, "agent static preparation");
            return;
        }
    }
    throw std::runtime_error("agent static fixture did not settle");
}
void agentComposition() {
    for (bool flight : {false, true})
        for (bool detour : {false, true}) {
            Fixture fixture(flight, detour);
            SearchRegistry search;
            WorkBudget planWork(credits), sessionWork(credits);
            auto statics = agentBuilder(fixture).search(search);
            auto incremental = agentBuilder(fixture).search(fixture.registry);
            auto planned =
                statics.open(agentRequest(fixture, false), {22, 1}, planWork, fixture.memory);
            auto repaired = incremental.openSession(agentRequest(fixture, true),
                                                    {{22, 1}, {40, 1}, {41, 1}},
                                                    sessionWork,
                                                    fixture.memory);
            require(planned.plan && repaired.session, "both native agent terminals");
            finish(*planned.plan);
            ready(*repaired.session);
            require(planned.plan->configuration().values().strategy == searchAlgorithms::aStar
                        && repaired.session->configuration().values().strategy
                               == searchAlgorithms::lpaStar
                        && repaired.session->configuration().provenance().effective
                               == SourceRevision{62, 1}
                        && planned.plan->configuration().hasMovements()
                        && repaired.session->configuration().hasMovements(),
                    "actual main/repair choice, catalogue and provenance");
            require(planned.plan->prepared()->request().initial == fixture.initial
                        && repaired.session->prepared()->request().terminal == fixture.terminal,
                    "owned endpoints");
            WorkBudget untouched(credits);
            require(
                !statics.build(
                            fixture.initial, fixture.terminal, {22, 2}, untouched, fixture.memory)
                        .plan
                    && untouched.used() == 0,
                "request never mutates the original builder");
        }
}
void agentOwnership() {
    for (bool flight : {false, true}) {
        Fixture fixture(flight);
        WorkBudget work(credits);
        std::weak_ptr<MovementWorld> current = fixture.current, snapshot = fixture.snapshot;
        std::weak_ptr<const GroundMesh> mesh = fixture.mesh;
        std::weak_ptr<const Volume> volume = fixture.volume;
        std::optional<AgentPlanRequest> request = agentRequest(fixture, true);
        NavigationSessionBuild result;
        {
            auto builder = agentBuilder(fixture).search(fixture.registry);
            result =
                builder.openSession(*request, {{22, 1}, {40, 1}, {41, 1}}, work, fixture.memory);
        }
        require(bool(result.session), "temporary request profile and builder sources retained");
        request.reset();
        fixture.current.reset();
        fixture.snapshot.reset();
        fixture.mesh.reset();
        fixture.volume.reset();
        fixture.sampler.reset();
        fixture.choices[0].model.reset();
        fixture.durations = {0, 0};
        require(!current.expired() && !snapshot.expired()
                    && (flight ? !volume.expired() : !mesh.expired()),
                "result keeps actual worlds and provider storage");
        ready(*result.session);
        result.session.reset();
        require(current.expired() && snapshot.expired()
                    && (flight ? volume.expired() : mesh.expired()),
                "last result releases owned inputs");
    }
    Fixture fixture(false);
    auto builder = agentBuilder(fixture).search(fixture.registry);
    auto request = agentRequest(fixture, true);
    WorkBudget work(credits), nested(credits);
    bool entered{};
    fixture.sampler->callback = [&] {
        if (entered)
            return;
        entered = true;
        auto refused =
            builder.openSession(request, {{22, 2}, {40, 2}, {41, 2}}, nested, fixture.memory);
        require(!refused.session && refused.problem.issue == NavigationIssue::invalidInput
                    && nested.used() == 0,
                "same builder reentry refused before callbacks/work");
    };
    auto result = builder.openSession(request, {{22, 1}, {40, 1}, {41, 1}}, work, fixture.memory);
    require(entered && !result.session && result.problem.issue == NavigationIssue::invalidInput,
            "reentered outer composition never publishes an owner");
}
void agentValidity() {
    Fixture fixture;
    auto builder = agentBuilder(fixture).search(fixture.registry);
    WorkBudget work(credits);
    auto attempt = [&](const AgentPlanRequest& request) {
        const auto before = work.used();
        auto result =
            builder.openSession(request, {{22, 1}, {40, 1}, {41, 1}}, work, fixture.memory);
        require(!result.session && work.used() == before,
                "agent preflight has no callbacks or work");
        return result.problem.issue;
    };
    require(attempt(agent({1}).from(fixture.initial)) == NavigationIssue::invalidInput,
            "missing goal");
    auto request = agentRequest(fixture, true);
    request.in({});
    require(attempt(request) == NavigationIssue::invalidSettings,
            "explicit null current never inherits");
    request = agentRequest(fixture, true);
    request.planning({});
    require(attempt(request) == NavigationIssue::invalidSettings,
            "explicit null snapshot never inherits");
    request = agentRequest(fixture, true);
    request.usingProfile(agentProfile(fixture, false));
    require(attempt(request) == NavigationIssue::unsupported,
            "static-only profile never fabricates repair");
    request = agentRequest(fixture, true);
    builder.body({2}, fixture.current);
    require(attempt(request) == NavigationIssue::invalidInput, "wrong body cannot be overwritten");
    SearchRegistry search;
    auto statics = agentBuilder(fixture).search(search);
    require(statics.open(request, {22, 1}, work, fixture.memory).problem.issue
                == NavigationIssue::unsupported,
            "static plan refuses a distinct planning snapshot it cannot use");
    auto missing = agentRequest(fixture, false);
    builder = agentBuilder(fixture).search(fixture.registry);
    require(attempt(missing) == NavigationIssue::invalidSettings,
            "session needs explicit planning owner");
}
void agentResources() {
    for (bool flight : {false, true}) {
        Fixture fixture(flight);
        auto request = agentRequest(fixture, true);
        auto builder = agentBuilder(fixture).search(fixture.registry);
        WorkBudget baseline(credits);
        auto measured =
            builder.openSession(request, {{22, 1}, {40, 1}, {41, 1}}, baseline, fixture.memory);
        require(bool(measured.session), "measure agent session opening");
        const auto opening = baseline.used();
        measured.session.reset();
        WorkBudget exact(opening), less(opening - 1);
        auto pass =
            builder.openSession(request, {{22, 1}, {40, 1}, {41, 1}}, exact, fixture.memory);
        auto refused =
            builder.openSession(request, {{22, 1}, {40, 1}, {41, 1}}, less, fixture.memory);
        require(pass.session && !refused.session && less.used() <= opening - 1,
                "exact then one less original session grant");
        auto config = agentProfile(fixture);
        auto disabled = config.repair->values();
        disabled.search.maximumStates = 0;
        config.repair = resolve(disabled);
        request.usingProfile(config);
        WorkBudget memory(credits);
        require(!builder.openSession(request, {{22, 1}, {40, 1}, {41, 1}}, memory, fixture.memory)
                     .session,
                "zero search capacity not replaced by a hidden budget");
        std::printf("agent %s opening=%llu requestBytes=%zu builderBytes=%zu\n",
                    flight ? "Volume" : "Ground",
                    static_cast<unsigned long long>(opening),
                    sizeof(AgentPlanRequest),
                    sizeof(NavigationBuilder));
    }
}
void agentExecution() {
    for (bool flight : {false, true}) {
        Fixture fixture(flight);
        auto request = agentRequest(fixture, true);
        WorkBudget planning(credits), repair(credits), authority(credits), physics(credits);
        auto result =
            agentBuilder(fixture)
                .search(fixture.registry)
                .openSession(request, {{22, 1}, {40, 1}, {41, 1}}, planning, fixture.memory);
        require(bool(result.session), "agent session physical opening");
        ready(*result.session);
        auto blocked = fixture.world(2, true);
        fixture.publish(2, true);
        auto changes = fixture.changes({40, 1}, {40, 2});
        require(result.session->update(blocked, changes, {41, 2}, repair).accepted(),
                "explicit native repair episode");
        require(finish(*result.session).phase == NavigationSessionPhase::noPath,
                "blocked world refuses");
        WorkBudget reopen(credits);
        auto fresh = fixture.world(3, false);
        fixture.publish(3, false);
        auto opened = fixture.changes({40, 2}, {40, 3});
        require(result.session->update(fresh, opened, {41, 3}, reopen).accepted(),
                "observed current world remains separate");
        ready(*result.session);
        Contacts contacts(flight);
        ForceHost host(*fixture.current, contacts, {1}, fixture.initial, forceSettings(flight));
        WorkContext context{physics, fixture.memory};
        require(result.session->admit({42, 1}, authority).status
                    == NavigationAdmissionStatus::ready,
                "existing authority admitted explicitly");
        auto begin = result.session->propose(host.observe({1}, context), .125);
        require(begin && begin->command, "explicit Begin");
        result.session->acknowledge(host.submit(*begin->command, context));
        result.session->requestInterruption();
        run(*result.session, host, context, ExecutionPhase::interrupted);
        require(!host.snapshot().owner
                    && result.session->execution()->authority == ExecutionAuthority::notOwned,
                "observed stop frees the same native authority");
    }
}

constexpr NavigationContextLimits contextLimits{4, 16, 8, 1 << 20};
NavigationBuilder contextBuilder(Fixture& fixture) {
    return agentBuilder(fixture)
        .search(std::make_shared<SearchRegistry>())
        .repair(std::make_shared<IncrementalSearchRegistry>());
}
NavigationContext context(Fixture& fixture) {
    WorkBudget setup(credits);
    auto result = contextBuilder(fixture).capture(contextLimits, setup, fixture.memory);
    require(bool(result.context), "captured native navigation context");
    return std::move(*result.context);
}
AgentPlanRequest
contextRequest(const NavigationContext& navigation, Fixture& fixture, bool session) {
    auto request = navigation.agent({1})
                       .usingProfile(agentProfile(fixture))
                       .in(fixture.current)
                       .from(fixture.initial)
                       .goal(fixture.terminal);
    if (session)
        request.planning(fixture.snapshot);
    return request;
}
void contextComposition() {
    for (bool flight : {false, true}) {
        Fixture fixture(flight, true);
        auto navigation = context(fixture);
        auto profile = agentProfile(fixture);
        for (std::size_t count : {1, 16, 128}) {
            const auto allocations = fixture.memory.allocations;
            std::vector<AgentPlanRequest> requests;
            requests.reserve(count);
            for (std::size_t index = 0; index < count; ++index)
                requests.push_back(navigation.agent({index + 1}).usingProfile(profile));
            require(fixture.memory.allocations == allocations,
                    "request handles never recopy tables or allocate on the captured PMR");
        }
        WorkBudget staticWork(credits), sessionWork(credits);
        auto planned =
            contextRequest(navigation, fixture, false).open({22, 1}, staticWork, fixture.memory);
        auto incremental =
            contextRequest(navigation, fixture, true)
                .openSession({{22, 1}, {40, 1}, {41, 1}}, sessionWork, fixture.memory);
        require(planned.plan && incremental.session,
                "both autonomous terminals use the real owners");
        finish(*planned.plan);
        ready(*incremental.session);
        require(planned.plan->configuration().values().strategy == searchAlgorithms::aStar
                    && incremental.session->configuration().values().strategy
                           == searchAlgorithms::lpaStar,
                "owned search and repair families stay distinct");
        WorkBudget setup(credits), rawWork(credits);
        auto raw = agentBuilder(fixture)
                       .configuration(fixture.config)
                       .movements(fixture.choices)
                       .search(std::make_shared<IncrementalSearchRegistry>())
                       .capture(contextLimits, setup, fixture.memory);
        require(raw.context && raw.statistics.choices == 1 && raw.statistics.durations == 2
                    && raw.statistics.variants == (flight ? 1 : 0),
                "raw tables copied once under caps");
        fixture.durations = {0, 0};
        fixture.choices[0].model.reset();
        fixture.variants[0].velocity.x = std::numeric_limits<double>::quiet_NaN();
        auto captured = raw.context->agent({1})
                            .in(fixture.current)
                            .planning(fixture.snapshot)
                            .from(fixture.initial)
                            .goal(fixture.terminal)
                            .openSession({{22, 1}, {40, 1}, {41, 1}}, rawWork, fixture.memory);
        require(bool(captured.session), "captured durations/choices/variants survive source edits");
        raw.context.reset();
        ready(*captured.session);
    }
    MobileFixture advanced;
    WorkBudget setup(credits), planning(credits);
    auto captured = NavigationBuilder()
                        .configuration(advanced.config)
                        .source(advanced.source, {0}, {2})
                        .search(std::make_shared<IncrementalSearchRegistry>())
                        .capture(contextLimits, setup, advanced.memory);
    require(bool(captured.context), "owned advanced source is captured without reconfiguration");
    auto result = captured.context->agent({1})
                      .in(advanced.current)
                      .planning(advanced.snapshot)
                      .from(advanced.source->states[0])
                      .goal(advanced.source->states[2])
                      .openSession({{22, 1}, {40, 1}, {41, 1}}, planning, advanced.memory);
    require(bool(result.session), "advanced provider keeps its canonical endpoints and models");
    ready(*result.session);
}
void contextOwnership() {
    for (bool flight : {false, true}) {
        Fixture fixture(flight);
        std::weak_ptr<const SearchRegistry> staticRegistry;
        std::weak_ptr<const IncrementalSearchRegistry> repairRegistry;
        WorkBudget setup(credits), work(credits);
        std::optional<NavigationContext> navigation;
        {
            auto search = std::make_shared<SearchRegistry>();
            auto repair = std::make_shared<IncrementalSearchRegistry>();
            staticRegistry = search;
            repairRegistry = repair;
            auto result = agentBuilder(fixture).search(search).repair(repair).capture(
                contextLimits, setup, fixture.memory);
            navigation = std::move(result.context);
        }
        require(navigation.has_value(), "setup registry handles retained");
        std::optional<AgentPlanRequest> request = contextRequest(*navigation, fixture, true);
        navigation.reset();
        require(!staticRegistry.expired() && !repairRegistry.expired(),
                "request pins shared context");
        auto result = request->openSession({{22, 1}, {40, 1}, {41, 1}}, work, fixture.memory);
        require(bool(result.session), "context-free original setup still opens");
        request.reset();
        require(staticRegistry.expired() && repairRegistry.expired(),
                "queries own algorithms without pinning unused setup");
        ready(*result.session);
    }
    Fixture fixture(false);
    WorkBudget setup(credits), work(credits);
    std::optional<NavigationContext> navigation = context(fixture);
    std::optional<AgentPlanRequest> request = contextRequest(*navigation, fixture, true);
    navigation.reset();
    fixture.sampler->callback = [&] { request.reset(); };
    auto result = request->openSession({{22, 1}, {40, 1}, {41, 1}}, work, fixture.memory);
    require(result.session && !request, "outer opening pins context/request data across callbacks");
    ready(*result.session);
}
struct ContextResource final : std::pmr::memory_resource {
    rgn_tests::TrackingResource tracked;
    std::function<void()> onAllocate;
    bool armed{};
    void* do_allocate(std::size_t bytes, std::size_t alignment) override {
        if (armed && onAllocate) {
            armed = false;
            onAllocate();
        }
        return tracked.allocate(bytes, alignment);
    }
    void do_deallocate(void* value, std::size_t bytes, std::size_t alignment) override {
        tracked.deallocate(value, bytes, alignment);
    }
    bool do_is_equal(const std::pmr::memory_resource& other) const noexcept override {
        return this == &other;
    }
};
void contextValidity() {
    Fixture fixture(false);
    WorkBudget work(credits);
    auto reject = [&](NavigationBuilder builder, NavigationIssue issue) {
        const auto before = work.used();
        auto result = builder.capture(contextLimits, work, fixture.memory);
        require(!result.context && result.problem.issue == issue && work.used() == before,
                "borrowed/missing setup refused before capture work");
    };
    SearchRegistry borrowed;
    reject(agentBuilder(fixture).search(borrowed), NavigationIssue::unsupported);
    reject(NavigationBuilder()
               .search(std::make_shared<SearchRegistry>())
               .ground(*fixture.mesh, *fixture.sampler, {8, 1}, {128, 1 << 20}),
           NavigationIssue::unsupported);
    reject(contextBuilder(fixture).body({1}, *fixture.current), NavigationIssue::unsupported);
    reject(NavigationBuilder().search(std::make_shared<SearchRegistry>()),
           NavigationIssue::invalidSettings);
    reject(agentBuilder(fixture), NavigationIssue::invalidSettings);
    auto missing = agent({1}).in(fixture.current).from(fixture.initial).goal(fixture.terminal);
    require(missing.open({22, 1}, work, fixture.memory).problem.issue
                == NavigationIssue::invalidSettings,
            "standalone request cannot invent a context");
    ContextResource memory;
    auto builder = contextBuilder(fixture);
    WorkBudget nested(credits);
    memory.onAllocate = [&] {
        auto result = builder.capture(contextLimits, nested, memory);
        require(!result.context && result.problem.issue == NavigationIssue::invalidInput
                    && nested.used() == 0,
                "reentrant capture refuses without allocation/work");
    };
    memory.armed = true;
    auto result = builder.capture(contextLimits, work, memory);
    require(!result.context && result.problem.issue == NavigationIssue::invalidInput
                && memory.tracked.live == 0,
            "outer reentry publishes no context or retained allocation");
}
void contextResources() {
    for (bool flight : {false, true}) {
        Fixture fixture(flight);
        auto builder = contextBuilder(fixture).movements(fixture.choices);
        WorkBudget setup(credits);
        auto measured = builder.capture(contextLimits, setup, fixture.memory);
        require(bool(measured.context), "context resource baseline");
        const auto stats = measured.statistics;
        require(stats.work == 1 + stats.choices + stats.durations + stats.variants,
                "explicit linear setup work ledger");
        measured.context.reset();
        auto exact = contextLimits;
        exact.maximumBytes = stats.peakBytes;
        WorkBudget exactWork(stats.work), lessWork(stats.work - 1), memoryWork(credits);
        auto passed = builder.capture(exact, exactWork, fixture.memory);
        require(passed.context && passed.statistics.peakBytes == stats.peakBytes,
                "exact setup grant and payload cap");
        auto refused = builder.capture(exact, lessWork, fixture.memory);
        require(!refused.context && refused.problem.issue == NavigationIssue::workLimit,
                "one less setup credit");
        --exact.maximumBytes;
        refused = builder.capture(exact, memoryWork, fixture.memory);
        require(!refused.context && refused.problem.issue == NavigationIssue::memoryLimit,
                "one less captured payload byte");
        auto inputs = contextLimits;
        inputs.memory = NavigationContextMemory::copiedInputs;
        const auto beforeInputs = fixture.memory.live;
        auto measuredInputs = builder.capture(inputs, memoryWork, fixture.memory);
        const auto inputStats = measuredInputs.statistics;
        require(measuredInputs.context && inputStats.contextControlBytes > 0
                    && inputStats.peakBytes < stats.peakBytes && stats.contextControlBytes == 0
                    && inputStats.work == stats.work,
                "only copied inputs consume the separate quota");
        measuredInputs.context.reset();
        require(fixture.memory.live == beforeInputs,
                "separate fixed and payload allocations retire");
        inputs.maximumBytes = inputStats.peakBytes;
        auto inputExact = builder.capture(inputs, memoryWork, fixture.memory);
        require(inputExact.context && inputExact.statistics.peakBytes == inputs.maximumBytes,
                "exact copied byte grant");
        inputExact.context.reset();
        --inputs.maximumBytes;
        auto inputRefused = builder.capture(inputs, memoryWork, fixture.memory);
        require(!inputRefused.context && inputRefused.problem.issue == NavigationIssue::memoryLimit
                    && fixture.memory.live == beforeInputs,
                "one less copied byte refuses without publication or retained allocation");
        if (!flight) {
            inputs.maximumBytes = 0;
            auto empty = contextBuilder(fixture).capture(inputs, memoryWork, fixture.memory);
            require(empty.context && empty.statistics.residentBytes == 0
                        && empty.statistics.peakBytes == 0,
                    "no copied inputs need no payload allowance");
        }
        auto count = contextLimits;
        count.maximumDurations = 1;
        refused = builder.capture(count, memoryWork, fixture.memory);
        require(!refused.context && refused.problem.issue == NavigationIssue::memoryLimit,
                "duration count cap precedes copying");
        count = contextLimits;
        count.maximumChoices = 0;
        require(!builder.capture(count, memoryWork, fixture.memory).context,
                "choice count zero preserved");
        if (flight) {
            count = contextLimits;
            count.maximumVariants = 0;
            require(!builder.capture(count, memoryWork, fixture.memory).context,
                    "variant count zero preserved");
        }
        const auto live = fixture.memory.live;
        fixture.memory.refuse = true;
        auto allocation = builder.capture(contextLimits, memoryWork, fixture.memory);
        fixture.memory.refuse = false;
        require(!allocation.context
                    && allocation.problem.issue == NavigationIssue::allocationFailure
                    && fixture.memory.live == live,
                "upstream allocation failure atomic");
        std::printf("context %s work=%llu payload=%zu peak=%zu quotaControl=%zu\n",
                    flight ? "Volume" : "Ground",
                    static_cast<unsigned long long>(stats.work),
                    stats.residentBytes,
                    stats.peakBytes,
                    stats.quotaControlBytes);
    }
}
void contextExecution() {
    for (bool flight : {false, true}) {
        Fixture fixture(flight);
        auto navigation = context(fixture);
        WorkBudget firstWork(credits), secondWork(credits), repair(credits), authority(credits),
            physics(credits);
        auto request = contextRequest(navigation, fixture, true);
        auto first = request.openSession({{22, 1}, {40, 1}, {41, 1}}, firstWork, fixture.memory);
        auto second = request.openSession({{22, 1}, {40, 1}, {41, 1}}, secondWork, fixture.memory);
        require(first.session && second.session, "independent sessions share one immutable setup");
        ready(*first.session);
        ready(*second.session);
        const auto untouched = secondWork.used();
        auto blocked = fixture.world(2, true);
        fixture.publish(2, true);
        auto changes = fixture.changes({40, 1}, {40, 2});
        require(first.session->update(blocked, changes, {41, 2}, repair).accepted(),
                "first explicit repair");
        require(finish(*first.session).phase == NavigationSessionPhase::noPath
                    && second.session->report().phase == NavigationSessionPhase::ready
                    && secondWork.used() == untouched,
                "another query retains its solver and grant");
        WorkBudget reopen(credits);
        auto fresh = fixture.world(3, false);
        fixture.publish(3, false);
        auto opened = fixture.changes({40, 2}, {40, 3});
        require(first.session->update(fresh, opened, {41, 3}, reopen).accepted(),
                "same session explicit reopen");
        ready(*first.session);
        Contacts contacts(flight);
        ForceHost host(*fixture.current, contacts, {1}, fixture.initial, forceSettings(flight));
        WorkContext physical{physics, fixture.memory};
        require(first.session->admit({42, 1}, authority).status == NavigationAdmissionStatus::ready,
                "captured setup delegates existing authority");
        auto begin = first.session->propose(host.observe({1}, physical), .125);
        require(begin && begin->command, "captured setup produces real Begin");
        first.session->acknowledge(host.submit(*begin->command, physical));
        first.session->requestInterruption();
        run(*first.session, host, physical, ExecutionPhase::interrupted);
        require(!host.snapshot().owner && secondWork.used() == untouched,
                "observed release never renews another grant");
    }
}

NavigationStop initialStop(Fixture& f,
                           const NavigationContext& navigation,
                           ForceHost& host,
                           WorkContext& physical) {
    WorkBudget planning(credits), execution(credits);
    auto made = contextRequest(navigation, f, true)
                    .openSession({{22, 1}, {40, 1}, {41, 1}}, planning, f.memory);
    require(bool(made.session), "initial stop session");
    ready(*made.session);
    require(made.session->admit({42, 1}, execution).committed, "initial stop authority");
    const auto begin = made.session->propose(host.observe({1}, physical), .125);
    made.session->acknowledge(host.submit(*begin->command, physical));
    made.session->requestInterruption();
    run(*made.session, host, physical, ExecutionPhase::interrupted);
    const auto proof = made.session->stopped();
    require(bool(proof), "applied stop can be captured before retiring the old owner");
    return *proof;
}
AgentPlanRequest restartRequest(const NavigationContext& navigation,
                                Fixture& f,
                                const NavigationStop& stop,
                                MovementObservation observation) {
    return navigation.agent({1})
        .usingProfile(agentProfile(f))
        .in(f.current)
        .planning(f.snapshot)
        .afterStop(stop, observation)
        .goal(f.terminal);
}
void restartValues() {
    static_assert(!std::is_default_constructible_v<NavigationStop>);
    static_assert(std::is_copy_constructible_v<NavigationStop>);
    for (const bool flight : {false, true}) {
        Fixture f(flight);
        std::optional<NavigationContext> navigation{context(f)};
        Contacts contacts(flight);
        ForceHost host(*f.current, contacts, {1}, f.initial, forceSettings(flight));
        WorkBudget physics(credits), work(credits);
        WorkContext physical{physics, f.memory};
        const auto proof = initialStop(f, *navigation, host, physical);
        auto observation = host.snapshot();
        auto request = restartRequest(*navigation, f, proof, observation);
        const auto allocations = f.memory.allocations;
        request.afterStop(proof, observation);
        auto copied = request;
        observation.state.position.x = 999;
        navigation.reset();
        require(f.memory.allocations == allocations, "copying stop/request has no PMR allocation");
        auto made = copied.openSession({{23, 1}, {50, 1}, {51, 1}}, work, f.memory);
        require(bool(made.session), "new session survives old owner/context closure");
        ready(*made.session);
        require(made.session->prepared()->request().initial == proof.observation().state
                    && made.session->report().search.episode == 1 && !made.session->execution(),
                "omitted from uses the owned stopped state and opens a real fresh query");
        WorkBudget denied(0);
        auto missing = copied.afterStop({}, host.snapshot())
                           .openSession({{24, 1}, {52, 1}, {53, 1}}, denied, f.memory);
        require(!missing.session && missing.problem.issue == NavigationIssue::invalidInput
                    && denied.used() == 0 && !denied.exhausted(),
                "explicit missing proof cannot silently become an ordinary opening");
    }
}
void restartAuthority() {
    Fixture f;
    auto navigation = context(f);
    WorkBudget planning(credits), execution(credits), physics(credits), restart(credits),
        next(credits);
    auto made = contextRequest(navigation, f, true)
                    .openSession({{22, 1}, {40, 1}, {41, 1}}, planning, f.memory);
    ready(*made.session);
    require(!made.session->stopped(), "a free body alone is no interruption proof");
    Contacts contacts(true);
    ForceHost host(*f.current, contacts, {1}, f.initial, forceSettings(true));
    WorkContext physical{physics, f.memory};
    require(made.session->admit({42, 1}, execution).committed, "initial live owner");
    auto begin = made.session->propose(host.observe({1}, physical), .125);
    made.session->acknowledge(host.submit(*begin->command, physical));
    require(!made.session->stopped(), "an engaged owner has no stop proof");
    made.session->requestInterruption();
    const auto stop = made.session->propose(host.observe({1}, physical), .125);
    made.session->acknowledge(host.submit(*stop->command, physical));
    for (unsigned tick = 0; tick < 100 && host.stopping(); ++tick)
        host.safetyTick(.125, physical);
    require(!host.snapshot().owner && !made.session->stopped(),
            "physical release without reconciliation is still an unknown command");
    WorkBudget denied(0);
    auto blocked = navigation.agent({1})
                       .usingProfile(agentProfile(f))
                       .in(f.current)
                       .planning(f.snapshot)
                       .afterStop(made.session->stopped(), host.snapshot())
                       .goal(f.terminal)
                       .openSession({{23, 1}, {50, 1}, {51, 1}}, denied, f.memory);
    require(!blocked.session && denied.used() == 0, "unknown stop cannot open a replacement");
    made.session->acknowledge(
        host.reconcile(stop->command->execution(), stop->command->sequence(), physical));
    auto proof = made.session->stopped();
    require(bool(proof), "reconciled stop proof");
    auto request = restartRequest(navigation, f, *proof, host.snapshot());
    made.session.reset();
    auto replacement = request.openSession({{23, 1}, {50, 1}, {51, 1}}, restart, f.memory);
    require(bool(replacement.session), "replacement query created from independent inputs");
    ready(*replacement.session);
    require(!replacement.session->admit({42, 2}, next).committed && next.used() == 0,
            "a restarted owner cannot reuse the previous execution identity");
    require(replacement.session->admit({43, 1}, next).committed, "distinct explicit admission");
    run(*replacement.session, host, physical, ExecutionPhase::completed);
}
void restartJourneys() {
    for (const bool flight : {false, true})
        for (const bool persistent : {false, true})
            for (const bool offAnchor : {false, true}) {
                Fixture old(flight, true);
                auto oldContext = context(old);
                WorkBudget planning(credits), authority(credits), physics(credits), repair(credits),
                    restart(credits), admission(credits);
                auto first = contextRequest(oldContext, old, true)
                                 .openSession({{22, 1}, {40, 1}, {41, 1}}, planning, old.memory);
                ready(*first.session);
                const auto point = departure(*first.session);
                Contacts contacts(flight);
                ForceHost host(*old.current, contacts, {1}, old.initial, forceSettings(flight));
                WorkContext physical{physics, old.memory};
                require(first.session->admit({42, 1}, authority).committed, "moving LPA authority");
                prefix(*first.session, host, physical, point);
                if (offAnchor)
                    host.impulse({.01, 0, 0});
                first.session->requestInterruption();
                const auto stopped = confirmStop(*first.session, host, physical, point.id);
                const auto rejected =
                    first.session->reanchorFromStop({stopped, point.id, {}}, {41, 2}, repair);
                require(rejected.search.status == IncrementalUpdateStatus::requiresRestart
                            && !rejected.accepted(),
                        "fixed-start LPA honestly requires a new query");
                const auto proof = first.session->stopped();
                require(bool(proof), "stopped old canonical departure");
                first.session.reset();
                // A new mesh/SVO generation has no ID mapping to the old directory.
                // Only the physical anchor is supplied; no old SearchState is reused.
                Fixture fresh(flight, true, 2);
                auto navigation = context(fresh);
                auto profile = agentProfile(fresh, true, true);
                const auto canonical = point.state;
                auto makeRequest = [&](bool connector) {
                    auto request = navigation.agent({1})
                                       .usingProfile(profile)
                                       .in(fresh.current)
                                       .from(canonical)
                                       .afterStop(*proof,
                                                  host.snapshot(),
                                                  connector ? std::optional{NavigationStopConnector{
                                                                  fresh.choices[0].model, 2}}
                                                            : std::nullopt)
                                       .goal(fresh.terminal);
                    if (persistent)
                        request.planning(fresh.snapshot);
                    return request;
                };
                if (offAnchor) {
                    WorkBudget missing(credits);
                    if (persistent) {
                        const auto refused = makeRequest(false).openSession(
                            {{23, 1}, {50, 1}, {51, 1}}, missing, fresh.memory);
                        require(!refused.session
                                    && refused.problem.issue == NavigationIssue::unsupported
                                    && refused.problem.refusal == MovementRefusal::endpoint,
                                "off-anchor restart cannot invent a connector");
                    } else {
                        const auto refused =
                            makeRequest(false).open({23, 1}, missing, fresh.memory);
                        require(!refused.plan
                                    && refused.problem.issue == NavigationIssue::unsupported
                                    && refused.problem.refusal == MovementRefusal::endpoint,
                                "static restart cannot invent a connector");
                    }
                }
                auto input = makeRequest(offAnchor);
                const std::array<std::shared_ptr<const MovementModel>, 1> allowed{
                    fresh.choices[0].model};
                auto steering = std::make_shared<SteeringRegistry>();
                if (persistent) {
                    auto made =
                        input.openSession({{23, 1}, {50, 1}, {51, 1}}, restart, fresh.memory);
                    require(bool(made.session), "fresh generated repair context");
                    ready(*made.session);
                    require(made.session->report().source == SourceRevision{23, 1}
                                && made.session->report().search.episode == 1,
                            "new identities and fresh LPA workspace, no invented delta");
                    auto guide = made.session->prepared()->revision();
                    NavigationFollowingInput following{
                        steering, {{80, 1}, guide, allowed, {}}, {81, 1}};
                    require(made.session->follow({43, 1}, following, admission).committed,
                            "same following owner accepts a confirmed restart");
                    run(*made.session, host, physical, ExecutionPhase::completed);
                } else {
                    auto made = input.open({23, 1}, restart, fresh.memory);
                    require(bool(made.plan), "fresh generated static context");
                    finish(*made.plan);
                    std::optional<MovementExecution> execution;
                    NavigationFollowingInput following{
                        steering,
                        {{80, 1}, made.plan->prepared()->revision(), allowed, {}},
                        {81, 1}};
                    require(!made.plan->follow(execution, {42, 2}, following, admission).committed,
                            "static following keeps the same identity barrier");
                    require(made.plan->follow(execution, {43, 1}, following, admission).committed,
                            "static following composes the stopped origin");
                    for (unsigned tick = 0;
                         tick < 10000 && execution->report().phase != ExecutionPhase::completed;
                         ++tick) {
                        const auto command = execution->propose(host.observe({1}, physical), .125);
                        require(bool(command.command), "restarted static command");
                        execution->acknowledge(host.submit(*command.command, physical));
                    }
                    require(execution->report().phase == ExecutionPhase::completed
                                && !host.snapshot().owner,
                            "restarted static following arrives and releases");
                }
                require((host.snapshot().state.position - fresh.terminal.position).length() < 1e-6,
                        "new Ground/Volume problem physically reaches its goal");
            }
}
void restartResources() {
    Fixture f;
    auto navigation = context(f);
    Contacts contacts(true);
    ForceHost host(*f.current, contacts, {1}, f.initial, forceSettings(true));
    WorkBudget physics(credits);
    WorkContext physical{physics, f.memory};
    const auto proof = initialStop(f, navigation, host, physical);
    auto request = restartRequest(navigation, f, proof, host.snapshot());
    std::uint64_t exact{};
    for (unsigned mode = 0; mode < 3; ++mode) {
        WorkBudget work(mode == 0 ? credits : exact - (mode == 2 ? 1 : 0));
        auto result = request.openSession({{23, 1}, {50, 1}, {51, 1}}, work, f.memory);
        require(bool(result.session), "restart creates its real query under the supplied grant");
        for (unsigned tick = 0;
             tick < 10000 && result.session->report().phase == NavigationSessionPhase::planning;
             ++tick)
            result.session->advance(64);
        if (mode == 0) {
            exact = work.used();
            std::printf("restart work=%llu control_bytes=%zu source_bytes=%zu\n",
                        static_cast<unsigned long long>(exact),
                        result.session->report().controlBytes,
                        result.session->report().sourceResidentBytes);
        }
        if (mode < 2)
            require(result.session->report().phase == NavigationSessionPhase::ready
                        && !work.exhausted(),
                    "exact measured restart grant suffices");
        else
            require(result.session->report().phase == NavigationSessionPhase::failed
                        && work.exhausted() && !result.session->prepared()
                        && !result.session->execution(),
                    "one missing credit cannot publish success or grow the grant");
    }
    WorkBudget none(0);
    const auto allocations = f.memory.allocations;
    auto refused = request.openSession({{23, 1}, {50, 1}, {51, 1}}, none, f.memory);
    require(!refused.session && refused.problem.issue == NavigationIssue::workLimit
                && f.memory.allocations == allocations,
            "zero grant refuses before source allocation");
    f.memory.refuse = true;
    WorkBudget allocation(credits);
    auto failed = request.openSession({{23, 1}, {50, 1}, {51, 1}}, allocation, f.memory);
    f.memory.refuse = false;
    require(!failed.session
                && (failed.problem.issue == NavigationIssue::allocationFailure
                    || failed.problem.source == SearchSourceStatus::allocationFailure),
            "upstream failure never returns a replacement session");
}
void restartEpochs() {
    for (const bool flight : {false, true}) {
        Fixture f(flight);
        auto navigation = context(f);
        Contacts contacts(flight);
        ForceHost host(*f.current, contacts, {1}, f.initial, forceSettings(flight));
        WorkBudget physics(credits), next(credits), authority(credits);
        WorkContext physical{physics, f.memory};
        const auto proof = initialStop(f, navigation, host, physical);
        auto old = host.snapshot();
        --old.version;
        WorkBudget denied(0);
        require(!restartRequest(navigation, f, proof, old)
                        .openSession({{23, 1}, {50, 1}, {51, 1}}, denied, f.memory)
                        .session
                    && denied.used() == 0,
                "an older observation cannot use the stop proof");
        require(host.canPublishScene(), "only a released stopped body can change world");
        f.publish(2, false);
        host.publishedScene(proof.observation().state.support, forceSettings(flight));
        auto fresh = host.snapshot();
        auto request = restartRequest(navigation, f, proof, fresh);
        require(!request.openSession({{23, 1}, {50, 1}, {51, 1}}, denied, f.memory).session
                    && denied.used() == 0,
                "new epoch requires a physical connector");
        request.afterStop(proof, fresh, NavigationStopConnector{f.choices[0].model, 2});
        require(!request.openSession({{23, 1}, {50, 1}, {51, 1}}, denied, f.memory).session
                    && denied.used() == 0,
                "a stale planning snapshot still refuses before work");
        f.snapshot = f.world(2, false);
        request.planning(f.snapshot);
        for (const bool planningEdit : {false, true}) {
            auto current = f.world(2, false), snapshot = f.world(2, false);
            auto* edited = planningEdit ? snapshot.get() : current.get();
            bool changed = false;
            current->hook = [edited, &changed](const MovementCandidate&,
                                               MovementTrajectory&,
                                               WorkContext&) -> std::optional<MovementBodyCheck> {
                changed = true;
                ++edited->version.revision;
                return std::nullopt;
            };
            auto contested = request;
            contested.in(current).planning(snapshot);
            WorkBudget mutation(credits);
            const auto refused =
                contested.openSession({{23, 1}, {50, 1}, {51, 1}}, mutation, f.memory);
            current->hook = {};
            require(changed && !refused.session && refused.problem.issue == NavigationIssue::stale,
                    "world edits during connector validation cannot publish a restart");
        }
        auto made = request.openSession({{23, 1}, {50, 1}, {51, 1}}, next, f.memory);
        require(bool(made.session), "fresh worlds and explicit connector form a new problem");
        ready(*made.session);
        require(made.session->report().stopConnectorCost.has_value(),
                "stationary connector after world edit is physically prepared and reported");
        require(made.session->admit({43, 1}, authority).committed, "new epoch admission");
        run(*made.session, host, physical, ExecutionPhase::completed);
    }
}
constexpr MissionActionId robotMove{1}, robotSignal{2};
constexpr MissionResourceId robotBodyResource{5};
constexpr std::array robotActions{robotMove};
constexpr MissionStateId robotIdle{1}, robotMoving{2}, robotDone{3}, robotFailed{4};
constexpr MissionEventId robotGo{1}, robotArrived{2}, robotError{3}, robotStopped{4};
constexpr MissionFactId robotAllowed{1};
constexpr MissionValue robotGoalKey{std::int64_t{17}};
constexpr double robotStep = .125;
constexpr RobotLimits robotLimits{
    {2, 1 << 16, 1 << 16, 0, 0}, 1 << 24, 2, 1 << 16, credits, credits, 64};

struct RobotProbe final : RobotHost {
    Fixture& fixture;
    ForceHost& body;
    std::shared_ptr<MovementWorld> current, snapshot;
    NavigationSessionRevisions revisions{{22, 1}, {40, 1}, {41, 1}};
    std::shared_ptr<SteeringRegistry> steering;
    std::optional<SourceRevision> authorizedGuide;
    std::optional<RobotStoppedStart> stopped;
    std::optional<std::uint64_t> executionIdentity;
    std::size_t requests{};
    bool waiting{};
    std::optional<MovementObservation> recorded;
    RobotProbe(Fixture& fixture, ForceHost& body)
        : fixture(fixture), body(body), current(fixture.current), snapshot(fixture.snapshot) {}

    ConditionReading read(PredicateId, const MissionObservationView&, WorkContext&) override {
        return {DecisionStatus::ready, ConditionTruth::trueValue};
    }

    RobotNavigationInput resolveNavigation(const MissionActionOrder& order,
                                           MovementBody moving,
                                           WorkContext& work) override {
        ++requests;
        if (!work.work.consume(1))
            return {DecisionStatus::workLimit, {}};
        if (waiting)
            return {DecisionStatus::waitingForObservation, {}};
        if (order.input != robotGoalKey || order.action != robotMove)
            return {DecisionStatus::invalidInput, {}};
        const auto observation = recorded ? *recorded : body.observe(moving, work);
        return {DecisionStatus::ready,
                RobotNavigationRequest{current,
                                       snapshot,
                                       observation,
                                       {observation.state, {}},
                                       {fixture.terminal, {}},
                                       revisions,
                                       executionIdentity.value_or(order.ticket.scope.owner),
                                       stopped}};
    }

    RobotFollowingInput resolveFollowing(const MissionActionOrder&,
                                         const MovementSequence& guide,
                                         WorkContext& work) override {
        if (!steering)
            return {DecisionStatus::ready, {}};
        if (!work.work.consume(1))
            return {DecisionStatus::workLimit, {}};
        authorizedGuide = guide.revision();
        return {DecisionStatus::ready,
                NavigationFollowingInput{
                    steering,
                    {{80, 1}, guide.revision(), std::span(&fixture.choices.front().model, 1), {}},
                    {81, 1}}};
    }
};

StateMachine robotMission(WorkContext& context,
                          bool signal = false,
                          MissionResourceId resource = robotBodyResource,
                          std::optional<Condition> guard = {}) {
    const std::array resources{resource};
    MissionActionBuilder plan({8, 4, 4, 4, 16384}, context);
    plan.action({robotMove, MissionValueKind::integer, MissionValueKind::unit, resources, true});
    if (signal) {
        plan.action({robotSignal, MissionValueKind::unit, MissionValueKind::unit, {}});
        plan.sequence().invoke(robotMove, robotGoalKey).invoke(robotSignal).end();
    } else {
        plan.invoke(robotMove, robotGoalKey);
    }
    const MissionActionBinding bound{
        plan.build().plan.value(), {2, 8192}, robotArrived, robotError, robotStopped, {}};
    StateMachineBuilder builder(1, {8, 8, 1, 8, 0, 32768, 0, 0, 0, 0, 1, 0}, context);
    if (guard)
        builder.fact(robotAllowed, MissionValueKind::boolean);
    return builder.initial(robotIdle)
        .state(robotIdle)
        .state(robotMoving)
        .state(robotDone, true)
        .state(robotFailed, true)
        .event(robotGo, MissionValueKind::unit)
        .event(robotArrived, MissionValueKind::unit)
        .event(robotError, MissionValueKind::unit)
        .event(robotStopped, MissionValueKind::unit)
        .act({robotIdle, robotGo, robotMoving, 0, {}, std::move(guard)}, bound)
        .transition({robotMoving, robotArrived, robotDone})
        .transition({robotMoving, robotError, robotFailed})
        .transition({robotMoving, robotStopped, robotMoving})
        .build()
        .machine.value();
}

struct JourneyTiming {
    using Clock = std::chrono::steady_clock;
    Clock::time_point start, firstCommand, firstMotion, released;

    double milliseconds(Clock::time_point event) const {
        return std::chrono::duration<double, std::milli>(event - start).count();
    }
};

struct RobotFixture {
    Fixture fixture;
    Contacts contacts;
    ForceHost target;
    NavigationContext navigation;
    NavigationProfile profile;
    std::shared_ptr<RobotProbe> host;
    WorkBudget work{credits};
    WorkContext operation{work, fixture.memory};

    explicit RobotFixture(bool flight = true, bool detour = false)
        : fixture(flight, detour), contacts(flight),
          target(*fixture.current, contacts, {1}, fixture.initial, forceSettings(flight)),
          navigation(context(fixture)), profile(agentProfile(fixture)),
          host(std::make_shared<RobotProbe>(fixture, target)) {}

    RobotBuilder
    builder(const StateMachine& mission, std::uint64_t owner = 800, MovementBody body = {1}) {
        RobotBuilder result(owner, body);
        result.mission(mission)
            .usingProfile(profile)
            .in(navigation)
            .host(host)
            .navigationActions(robotActions, robotBodyResource);
        return result;
    }

    void start(Robot& robot) {
        require(robot.post({robotGo, {}}, work) == MissionPostStatus::accepted
                    && robot.advance({}, operation).state == robotMoving,
                "logical transition installs the navigation action");
    }

    void admit(Robot& robot) {
        for (unsigned count = 0; count < 10000; ++count) {
            const auto result = robot.nextAction(operation);
            require(result.status == DecisionStatus::ready && !result.order,
                    "the registered action stays in the Robot");
            const auto state = robot.navigation();
            if (state && state->execution && state->execution->phase == ExecutionPhase::ready)
                return;
            if (result.navigation.issue != NavigationIssue::none)
                std::fprintf(stderr,
                             "robot planning issue=%d source=%d movement=%d refusal=%d\n",
                             int(result.navigation.issue),
                             int(result.navigation.source),
                             int(result.navigation.movement),
                             int(result.navigation.refusal));
            require(result.navigation.issue == NavigationIssue::none, "native planning succeeded");
        }
        throw std::runtime_error("robot admission did not settle");
    }

    MovementCommand proposal(Robot& robot, ForceHost& body, MovementBody identity = {1}) {
        auto result = robot.proposeMovement(body.observe(identity, operation), robotStep, work);
        require(result.status == DecisionStatus::ready && result.proposal
                    && result.proposal->command,
                "the native authority produces one physical command");
        return *result.proposal->command;
    }

    void apply(Robot& robot, ForceHost& body, const MovementCommand& command) {
        const auto receipt = body.submit(command, operation);
        require(robot.receiveMovement(receipt, work).status == DecisionStatus::ready,
                "the same authority receives the host receipt");
    }

    void finishMotion(Robot& robot,
                      ForceHost& body,
                      MovementBody identity = {1},
                      JourneyTiming* timing = nullptr) {
        for (unsigned count = 0; count < 10000; ++count) {
            const auto status = robot.navigation();
            require(status && status->execution, "the physical owner stays inspectable");
            if (status->awaitingMissionReceipt) {
                require(!robot.pendingMovement() && !body.snapshot().owner,
                        "the physical owner released before the logical result");
                if (timing)
                    timing->released = JourneyTiming::Clock::now();
                return;
            }
            if (const auto* pending = robot.pendingMovement()) {
                if (body.stopping())
                    body.safetyTick(robotStep, operation);
                const auto receipt =
                    body.reconcile(pending->execution(), pending->sequence(), operation);
                require(robot.receiveMovement(receipt, work).status == DecisionStatus::ready,
                        "reconcile the original command without a second submission");
            } else {
                const auto command = proposal(robot, body, identity);
                if (timing && timing->firstCommand == JourneyTiming::Clock::time_point{})
                    timing->firstCommand = JourneyTiming::Clock::now();
                apply(robot, body, command);
            }
            if (timing && timing->firstMotion == JourneyTiming::Clock::time_point{}
                && body.snapshot().state.position != fixture.initial.position)
                timing->firstMotion = JourneyTiming::Clock::now();
        }
        throw std::runtime_error("robot movement did not settle");
    }
};

void journeySample(const RobotFixture& env,
                   bool flight,
                   const JourneyTiming& timing,
                   std::clock_t cpu,
                   const RobotNavigationStatus& settled) {
    const auto& memory = env.fixture.memory;
    require(timing.firstCommand >= timing.start && timing.firstMotion > timing.firstCommand
                && timing.released >= timing.firstMotion && settled.planning && settled.execution
                && settled.execution->phase == ExecutionPhase::completed
                && env.target.snapshot().state == env.fixture.terminal
                && !env.target.snapshot().owner,
            "journey needs a first command, observed motion, arrival and release");
    std::printf("journey %s %.6f %.6f %.6f %.6f %zu %zu %zu %llu %llu\n",
                flight ? "volume" : "ground",
                timing.milliseconds(timing.firstCommand),
                timing.milliseconds(timing.firstMotion),
                timing.milliseconds(timing.released),
                1000. * (std::clock() - cpu) / CLOCKS_PER_SEC,
                memory.allocations,
                memory.peak,
                memory.live,
                static_cast<unsigned long long>(settled.planning->planningWork),
                static_cast<unsigned long long>(settled.execution->work));
}

void manualJourney(bool flight) {
    RobotFixture env(flight, flight);
    JourneyTiming timing{};
    const auto cpu = std::clock();
    timing.start = JourneyTiming::Clock::now();
    const auto mission = robotMission(env.operation);
    auto robot = env.builder(mission).open(robotLimits, env.operation).robot.value();
    env.start(robot);
    env.admit(robot);
    env.finishMotion(robot, env.target, {1}, &timing);
    const auto status = robot.navigation().value();
    require(robot.arrival().has_value()
                && robot.nextAction(env.operation).status == DecisionStatus::ready
                && robot.advance({}, env.operation).state == robotDone,
            "manual journey records the proof before retiring its action");
    journeySample(env, flight, timing, cpu, status);
}

constexpr RobotJourneyLimits journeyLimits{robotLimits, 16384, 32768, 8192};

RobotBuilder journeyBuilder(RobotFixture& env, std::uint64_t owner = 800, MovementBody body = {1}) {
    RobotBuilder builder(owner, body);
    builder.usingProfile(env.profile).in(env.navigation).host(env.host);
    return builder;
}

RobotJourney startJourney(RobotFixture& env) {
    auto opened = journeyBuilder(env).navigateTo(robotGoalKey, journeyLimits, env.operation);
    require(opened.status == DecisionStatus::ready && opened.journey, "open a standard journey");
    return std::move(*opened.journey);
}

void droneContracts() {
    using namespace rgn_tests;
    // The SVO contains the structural roof. A lower hanging panel is visible
    // only to the whole-body validator, including on the planning snapshot.
    Fixture fixture(true, false, 1, box({2.5, 2.1, 0}, {5.2, 8, 8}));
    fixture.initial.position = {.5, 1, 1};
    fixture.terminal.position = {7, 5.5, 1};
    const auto navigation = context(fixture);
    const auto profile = agentProfile(fixture);
    std::vector<std::byte> bytes(1 << 17);
    constexpr std::string_view config =
        "drone-v1 lpa* 128 128 8388608 spatial 20 1 100 100 100 10 control 100 "
        "cost 1 0 0 durations 2 3 free mass 2 force 1000 step .125 owner 800 goal 17";
    constexpr std::string_view geometry =
        "cube 0 8 voxel 2 roof 2.5 5.2 2.1 panel 1.35 full-z zero-gravity "
        "start .5 1 1 end 7 5.5 1 half .2 variant/10 .2";
    for (unsigned variant = 1; variant <= 4; ++variant) {
        const double half = variant / 10.;
        const bool fits = variant < 4;
        for (auto& world : {fixture.current, fixture.snapshot}) {
            world->version = {7, variant};
            world->shape = BodyBoxes({.2, half, .2});
            world->obstacles = {box({2.5, 1.35, 0}, {5.2, 8, 8})};
        }
        const RobotTraceScenario scene{{3, 1},
                                       {61, 1},
                                       fixture.current->version,
                                       {1},
                                       1,
                                       1,
                                       std::as_bytes(std::span(config)),
                                       std::as_bytes(std::span(geometry))};
        const auto run = [&](RobotTraceTrial& trial) {
            unsigned collisions = 0;
            auto& planning = *fixture.snapshot;
            planning.hook = [&](const MovementCandidate& candidate,
                                MovementTrajectory& path,
                                WorkContext& work) {
                const auto check = planning.validateBody(candidate, path, work);
                collisions += check.refusal == MovementRefusal::collision;
                return check;
            };
            Contacts contacts(true);
            ForceHost target(*fixture.current, contacts, {1}, fixture.initial, forceSettings(true));
            auto host = std::make_shared<RobotProbe>(fixture, target);
            WorkBudget budget(credits);
            WorkContext work{budget, fixture.memory};
            auto opened = RobotBuilder(800, {1})
                              .usingProfile(profile)
                              .in(navigation)
                              .host(host)
                              .navigateTo(robotGoalKey, journeyLimits, work);
            require(bool(opened.journey), "open drone");
            auto& journey = *opened.journey;
            if (trial.replay) {
                const auto& input = trial.replay->scenario();
                require(input.schema == scene.schema && input.world == scene.world
                            && input.profile == scene.profile && input.body.value == 1
                            && input.metresPerUnit == 1 && input.secondsPerTimeUnit == 1
                            && std::ranges::equal(input.configuration, scene.configuration)
                            && std::ranges::equal(input.geometry, scene.geometry),
                        "replay the exact drone variant");
                trial.verify(journey, work, host->waiting, host->recorded);
                require(trial.status == RobotTraceStatus::complete && !target.appliedCommands,
                        "isolated drone replay");
            } else {
                trial.exercise(
                    journey, target, fixture.current->version, host->waiting, work, robotStep, 512);
            }
            planning.hook = {};
            if (fits) {
                require(journey.arrival() && journey.arrival()->state == fixture.terminal,
                        "arrive after the ceiling");
            } else {
                require(collisions && journey.phase() == RobotJourneyPhase::failed
                            && !journey.arrival() && trial.settled.empty()
                            && target.snapshot().state == fixture.initial,
                        "block oversized drone");
            }
        };
        RobotTraceTrial automatic{};
        automatic.automatic = true;
        run(automatic);
        RobotTraceTrial manual{bytes};
        manual.writer.emplace(bytes, scene);
        run(manual);
        require(manual.status == RobotTraceStatus::complete && manual.settled == automatic.settled,
                "equivalent pilots");
        RobotReplay replay(manual.writer->bytes(), bytes.size());
        RobotTraceTrial offline{{}, &replay};
        run(offline);
        bool crossed = false, climbed = false;
        for (const auto& effect : manual.settled) {
            const auto p = effect.state.position, v = effect.state.velocity;
            require(effect.disposition == ExecutionReceiptStatus::applied && p.x >= .2
                        && p.y >= half && p.z >= .2 && p.x <= 7.8 && p.y <= 8 - half && p.z <= 7.8,
                    "observed body inside volume");
            if (p.x + .2 >= 2.5 && p.x - .2 <= 5.2) {
                require(p.y + half < 1.35, "observed clearance");
                crossed = true;
            }
            if (p.y + half >= 1.35) {
                require(crossed && p.x - .2 > 5.2, "rise beyond the panel");
                climbed = true;
            }
            auto scaled = [](double x) { return std::llround(x * 1e6); };
            std::printf("rgn-drone %u %llu %d %lld %lld %lld %lld %lld %lld %lld %d\n",
                        variant,
                        static_cast<unsigned long long>(effect.sequence),
                        int(effect.kind),
                        scaled(effect.time),
                        scaled(p.x),
                        scaled(p.y),
                        scaled(p.z),
                        scaled(v.x),
                        scaled(v.y),
                        scaled(v.z),
                        int(!effect.owner));
        }
        require(!fits || (crossed && climbed), "observed passage then climb");
    }
}

RobotJourneyStep driveJourney(RobotJourney& journey, ForceHost& target, WorkContext& context) {
    const auto step = journey.tick({}, target.snapshot(), robotStep, context);
    require(step.status == DecisionStatus::ready, "standard tick succeeds");
    if (step.command) {
        const auto applied = target.submit(*step.command, context);
        require(journey.receiveMovement(applied, context.work).status == DecisionStatus::ready,
                "apply exactly the new command");
    } else if (step.phase == RobotJourneyPhase::reconciling) {
        if (target.stopping())
            target.safetyTick(robotStep, context);
        const auto* pending = journey.pendingMovement();
        const auto receipt = target.reconcile(pending->execution(), pending->sequence(), context);
        require(journey.receiveMovement(receipt, context.work).status == DecisionStatus::ready,
                "reconcile the original command");
    }
    return step;
}

MovementCommand nextJourneyCommand(RobotJourney& journey, ForceHost& target, WorkContext& context) {
    for (unsigned i = 0; i < 10000; ++i) {
        const auto step = journey.tick({}, target.snapshot(), robotStep, context);
        require(step.status == DecisionStatus::ready && !journey.finished(), "await a command");
        if (step.command)
            return *step.command;
    }
    throw std::runtime_error("missing command");
}

struct JourneyTarget final : MovementCommandTarget {
    ForceHost& target;
    JourneyTiming timing{};
    unsigned submissions{}, reconciliations{};
    bool loseFirstReceipt{};
    explicit JourneyTarget(ForceHost& target) : target(target) {}
    MovementObservation observe(MovementBody body, WorkContext& work) override {
        return target.observe(body, work);
    }
    ExecutionReceipt submit(const MovementCommand& command, WorkContext& work) override {
        if (++submissions == 1)
            timing.firstCommand = JourneyTiming::Clock::now();
        const auto receipt = target.submit(command, work);
        if (loseFirstReceipt && submissions == 1)
            throw std::runtime_error("lost acknowledgement after effect");
        return receipt;
    }
    ExecutionReceipt
    reconcile(SourceRevision execution, std::uint64_t sequence, WorkContext& work) override {
        ++reconciliations;
        return target.reconcile(execution, sequence, work);
    }
};

void standardJourney(bool flight, bool measure = false) {
    RobotFixture env(flight, flight);
    JourneyTarget target(env.target);
    auto& timing = target.timing;
    WorkBudget physical(credits);
    WorkContext actuator{physical, env.fixture.memory};
    const auto cpu = std::clock();
    timing.start = JourneyTiming::Clock::now();
    auto limits = journeyLimits;
    if (!measure) {
        limits.robot.maximumPlanningTimePerPoll = std::chrono::seconds{1};
        limits.robot.planningStepsPerPoll = 1;
    }
    auto journey =
        journeyBuilder(env).navigateTo(robotGoalKey, limits, env.operation).journey.value();
    std::optional<MissionActionTicket> ticket;
    bool denied = false;
    for (unsigned i = 0; i < 10000 && !journey.finished(); ++i) {
        if (!measure && journey.arrival() && !denied) {
            WorkBudget exhausted(1);
            WorkContext refused{exhausted, env.fixture.memory};
            const auto retry = journey.tick({}, env.target.snapshot(), robotStep, refused);
            require(retry.status == DecisionStatus::workLimit && !retry.command && journey.arrival()
                        && !journey.finished(),
                    "lost terminal publication preserves confirmed arrival");
            denied = true;
        }
        const auto step =
            journey.tick({}, env.target.snapshot(), robotStep, env.operation, target, actuator);
        require(step.status == DecisionStatus::ready && !step.command,
                "the actuator is the only recipient");
        if (!measure && step.phase == RobotJourneyPhase::moving) {
            const auto state = journey.navigation();
            require(state && state->frame && state->frame->steps <= 1
                        && state->frame->workLimit == limits.robot.planningCredits
                        && state->frame->stop == NavigationFrameStop::settled,
                    "the last session slice remains inspectable while moving");
        }
        if (!ticket && journey.navigation())
            ticket = journey.navigation()->ticket;
        if (timing.firstMotion == JourneyTiming::Clock::time_point{}
            && env.target.snapshot().state.position != env.fixture.initial.position)
            timing.firstMotion = JourneyTiming::Clock::now();
        if (journey.arrival() && timing.released == JourneyTiming::Clock::time_point{})
            timing.released = JourneyTiming::Clock::now();
    }
    require(journey.phase() == RobotJourneyPhase::arrived && journey.arrival()
                && journey.arrival()->state == env.target.snapshot().state
                && !journey.pendingMovement() && ticket && journey.navigation()->ticket == *ticket
                && !journey.navigation()->awaitingMissionReceipt && (measure || denied),
            "terminal proof and ticket survive logical retirement");
    if (measure)
        journeySample(env, flight, timing, cpu, *journey.navigation());
    journey.cancel();
    require(!journey.tick({}, env.target.snapshot(), robotStep, env.operation).command
                && journey.phase() == RobotJourneyPhase::arrived && env.host->requests == 1,
            "a settled journey cannot restart");
}

void journeyReceipts() {
    RobotFixture env(false);
    auto journey = startJourney(env);
    const auto command = nextJourneyCommand(journey, env.target, env.operation);
    const auto receipt = env.target.submit(command, env.operation);
    auto stale = receipt;
    ++stale.sequence;
    require(journey.receiveMovement(stale, env.work).status == DecisionStatus::invalidInput,
            "foreign sequence rejected");
    const ExecutionReceipt unknown{
        command.execution(), command.sequence(), ExecutionReceiptStatus::unknown, {}, {}};
    require(journey.receiveMovement(unknown, env.work).status == DecisionStatus::ready,
            "uncertain effect still owned");
    for (unsigned i = 0; i < 3; ++i) {
        const auto step = journey.tick({}, env.target.snapshot(), robotStep, env.operation);
        require(!step.command && step.phase == RobotJourneyPhase::reconciling
                    && journey.pendingMovement()->sequence() == command.sequence(),
                "no second submission while uncertain");
    }
    const auto resolved =
        env.target.reconcile(command.execution(), command.sequence(), env.operation);
    require(journey.receiveMovement(resolved, env.work).status == DecisionStatus::ready
                && journey.receiveMovement(resolved, env.work).status
                       == DecisionStatus::invalidInput,
            "accept the original receipt once");
    for (unsigned i = 0; i < 1000 && !journey.finished(); ++i)
        driveJourney(journey, env.target, env.operation);
    require(journey.arrival() && !env.target.snapshot().owner, "reconciled journey arrives");

    RobotFixture automatic(false);
    JourneyTarget actuator(automatic.target);
    actuator.loseFirstReceipt = true;
    auto trip = startJourney(automatic);
    WorkBudget physical(credits);
    WorkContext input{physical, automatic.fixture.memory};
    for (unsigned i = 0; i < 1000 && !trip.finished(); ++i) {
        const auto before = actuator.submissions;
        const auto step = trip.tick(
            {}, automatic.target.snapshot(), robotStep, automatic.operation, actuator, input);
        if (step.status == DecisionStatus::callbackFailure) {
            require(step.phase == RobotJourneyPhase::reconciling && !step.command
                        && trip.pendingMovement() && actuator.submissions == 1,
                    "lost callback retains its execution identity");
        } else {
            require(step.status == DecisionStatus::ready && !step.command
                        && actuator.submissions <= before + 1,
                    "a tick cannot duplicate a submitted effect");
        }
    }
    require(trip.arrival() && actuator.reconciliations == 1 && !automatic.target.snapshot().owner,
            "recover the single lost receipt without a second begin");
}

void journeyCancellation() {
    for (unsigned commands : {0U, 1U, 2U}) {
        RobotFixture env;
        auto journey = startJourney(env);
        for (unsigned i = 0; i < commands; ++i) {
            const auto command = nextJourneyCommand(journey, env.target, env.operation);
            require(
                journey.receiveMovement(env.target.submit(command, env.operation), env.work).status
                    == DecisionStatus::ready,
                "begin or move");
        }
        journey.cancel();
        WorkBudget none(0);
        WorkContext empty{none, env.fixture.memory};
        const auto blocked = journey.tick({}, env.target.snapshot(), robotStep, empty);
        require(!blocked.command && blocked.status == DecisionStatus::workLimit
                    && !journey.finished(),
                "cancel stays latched through starvation");
        for (unsigned i = 0; i < 1000 && !journey.finished(); ++i) {
            const auto next = driveJourney(journey, env.target, env.operation);
            require(!next.command || next.command->kind() == MovementCommandKind::interrupt,
                    "never resume after intervention");
        }
        require(journey.phase() == RobotJourneyPhase::cancelled && !env.target.snapshot().owner
                    && !journey.arrival()
                    && (commands ? journey.stopped().has_value() : env.host->requests == 0),
                "only confirm cancellation after release");
    }
    // An exception is not evidence that the effect failed. Closing the
    // journey must reconcile first, then interrupt the same physical owner.
    RobotFixture env(false);
    auto journey = startJourney(env);
    JourneyTarget target(env.target);
    target.loseFirstReceipt = true;
    WorkBudget physical(credits);
    WorkContext actuator{physical, env.fixture.memory};
    for (unsigned i = 0; i < 1000 && !journey.finished(); ++i) {
        if (env.target.stopping())
            env.target.safetyTick(robotStep, actuator);
        const auto result =
            journey.tick({}, env.target.snapshot(), robotStep, env.operation, target, actuator);
        if (result.status == DecisionStatus::callbackFailure) {
            journey.cancel();
            require(!journey.finished() && journey.pendingMovement() && env.target.snapshot().owner,
                    "an uncertain command cannot be abandoned by close");
        } else
            require(result.status == DecisionStatus::ready, "close waits for the physical stop");
    }
    require(journey.phase() == RobotJourneyPhase::cancelled && journey.stopped()
                && target.submissions == 2 && target.reconciliations >= 1
                && !env.target.snapshot().owner,
            "lost begin followed by stop, with no intermediate motion");
}

void journeyLimitsAndRefusal() {
    RobotFixture env(false);
    {
        auto denied = startJourney(env);
        env.fixture.memory.refuse = true;
        const auto rejected = denied.tick({}, env.target.snapshot(), robotStep, env.operation);
        env.fixture.memory.refuse = false;
        require(rejected.status == DecisionStatus::allocationFailure && !rejected.command,
                "attempt allocation failure is reported without an effect");
        denied.cancel();
        const auto closed = denied.tick({}, env.target.snapshot(), robotStep, env.operation);
        require(closed.status == DecisionStatus::allocationFailure && denied.finished()
                    && denied.navigation() && denied.navigation()->ticket.scope.owner == 800
                    && denied.phase() == RobotJourneyPhase::failed && env.host->requests == 0,
                "late cancellation cannot erase an issued ticket or its refusal");
    }
    for (int duration : {0, -1}) {
        auto invalid = journeyLimits;
        invalid.robot.maximumPlanningTimePerPoll = std::chrono::nanoseconds{duration};
        require(!journeyBuilder(env).navigateTo(robotGoalKey, invalid, env.operation).journey,
                "immutable poll duration must allow progress");
    }
    for (auto field : {&RobotJourneyLimits::planBytes,
                       &RobotJourneyLimits::machineBytes,
                       &RobotJourneyLimits::actionBytes}) {
        auto limits = journeyLimits;
        limits.*field = 1;
        const auto opened = journeyBuilder(env).navigateTo(robotGoalKey, limits, env.operation);
        require(!opened.journey && opened.status == DecisionStatus::memoryLimit,
                "honor every definition and run quota");
    }
    const auto mission = robotMission(env.operation);
    require(!env.builder(mission).navigateTo(robotGoalKey, journeyLimits, env.operation).journey,
            "do not replace a user mission");
    auto journey = journeyBuilder(env)
                       .usingProfile(agentProfile(env.fixture, false))
                       .navigateTo(robotGoalKey, journeyLimits, env.operation)
                       .journey.value();
    env.host->waiting = true;
    require(!journey.tick({}, env.target.snapshot(), robotStep, env.operation).command
                && journey.tick({}, env.target.snapshot(), robotStep, env.operation).status
                       == DecisionStatus::waitingForObservation,
            "missing observation is recoverable");
    const auto ticket = journey.navigation()->ticket;
    env.host->waiting = false;
    for (unsigned i = 0; i < 8 && !journey.finished(); ++i)
        require(!journey.tick({}, env.target.snapshot(), robotStep, env.operation).command,
                "unsupported profile cannot command");
    require(journey.phase() == RobotJourneyPhase::failed
                && journey.problem().issue == NavigationIssue::unsupported
                && journey.navigation()->ticket == ticket && !env.target.snapshot().owner,
            "cause is still inspectable after failure");
}

void robotProfile() {
    RobotFixture env;
    const auto mission = robotMission(env.operation);
    const auto wrongClaim = robotMission(env.operation, false, {99});
    require(env.builder(wrongClaim).open(robotLimits, env.operation).status
                == DecisionStatus::invalidInput,
            "registered navigation invocations need the shared body claim");
    const std::array unknown{MissionActionId{99}};
    require(env.builder(mission)
                    .navigationActions(unknown, robotBodyResource)
                    .open(robotLimits, env.operation)
                    .status
                == DecisionStatus::invalidInput,
            "invalid action registration is refused before a live Robot exists");
    auto robot = env.builder(mission).open(robotLimits, env.operation).robot.value();
    env.start(robot);
    env.admit(robot);
    const auto report = robot.navigation();
    require(report->configuration == env.profile.repair->provenance().effective
                && report->planning->phase == NavigationSessionPhase::ready
                && report->execution->authority == ExecutionAuthority::notOwned
                && !env.target.snapshot().owner,
            "the profile repair snapshot is selected before physical authority");
    require(robot.cancelAction(env.work) == DecisionStatus::ready
                && robot.nextAction(env.operation).status == DecisionStatus::ready
                && robot.nextAction(env.operation).status == DecisionStatus::ready
                && robot.advance({}, env.operation).event == robotStopped,
            "an admitted but unstarted attempt closes without a physical command");
    const auto staticProfile = agentProfile(env.fixture, false);
    auto unsupported = env.builder(mission, 803)
                           .usingProfile(staticProfile)
                           .open(robotLimits, env.operation)
                           .robot.value();
    env.start(unsupported);
    require(unsupported.nextAction(env.operation).status == DecisionStatus::ready
                && unsupported.nextAction(env.operation).navigation.issue
                       == NavigationIssue::unsupported
                && !unsupported.pendingMovement(),
            "the session reports the original profile's missing repair capability");
    require(unsupported.nextAction(env.operation).status == DecisionStatus::ready
                && unsupported.advance({}, env.operation).state == robotFailed,
            "a profile without a session resolves through its declared failure event");
    const auto followingProfile = agentProfile(env.fixture, true, true);
    env.host->steering = std::make_shared<SteeringRegistry>();
    auto following = env.builder(mission, 804)
                         .usingProfile(followingProfile)
                         .open(robotLimits, env.operation)
                         .robot.value();
    env.start(following);
    env.admit(following);
    require(env.host->authorizedGuide == env.host->revisions.request,
            "following permissions are borrowed for the actual prepared guide");
    env.finishMotion(following, env.target);
    require(following.nextAction(env.operation).status == DecisionStatus::ready
                && following.advance({}, env.operation).state == robotDone,
            "the selected following policy uses the same physical receipt path");
}

void robotArrival(bool measure = false) {
    for (const bool flight : {false, true}) {
        RobotFixture env(flight, flight);
        const auto mission = robotMission(env.operation, true);
        auto robot = env.builder(mission).open(robotLimits, env.operation).robot.value();
        JourneyTiming timing{};
        if (measure)
            timing.start = JourneyTiming::Clock::now();
        env.start(robot);
        env.admit(robot);
        if (!measure) {
            const auto ticket = robot.navigation()->ticket;
            require(robot.receiveAction(
                        {ticket, MissionActionReceiptKind::succeeded, MissionValue{}}, env.work)
                        == DecisionStatus::invalidInput,
                    "only confirmed native motion can finish a navigation action");
        }
        env.finishMotion(robot, env.target, {1}, measure ? &timing : nullptr);
        const auto settled = robot.navigation();
        require(settled->execution->phase == ExecutionPhase::completed
                    && env.target.snapshot().state == env.fixture.terminal
                    && robot.state() == robotMoving,
                "observed arrival comes from the actual ground or volume route");
        if (measure) {
            require(timing.firstCommand >= timing.start && timing.firstMotion >= timing.firstCommand
                        && timing.released >= timing.firstMotion,
                    "journey timing requires an observed displacement and release");
            std::printf("latency domain=%s command_ms=%.6f motion_ms=%.6f release_ms=%.6f "
                        "allocations=%zu peak_bytes=%zu\n",
                        flight ? "volume" : "ground",
                        timing.milliseconds(timing.firstCommand),
                        timing.milliseconds(timing.firstMotion),
                        timing.milliseconds(timing.released),
                        env.fixture.memory.allocations,
                        env.fixture.memory.peak);
        }
        require(robot.nextAction(env.operation).status == DecisionStatus::ready
                    && !robot.navigation(),
                "the physical receipt is translated before dispatching siblings");
        const auto external = robot.nextAction(env.operation).order;
        require(external && external->action == robotSignal,
                "generic actions preserve their original host interface");
        require(robot.receiveAction({external->ticket, MissionActionReceiptKind::accepted, {}},
                                    env.work)
                        == DecisionStatus::ready
                    && robot.receiveAction(
                           {external->ticket, MissionActionReceiptKind::succeeded, MissionValue{}},
                           env.work)
                           == DecisionStatus::ready
                    && robot.advance({}, env.operation).state == robotDone,
                "the mission finishes after both native and generic actions");
        std::printf("robot_domain=%s planning_work=%llu execution_work=%llu\n",
                    flight ? "volume" : "ground",
                    static_cast<unsigned long long>(settled->planning->planningWork),
                    static_cast<unsigned long long>(settled->execution->work));
    }
}

void robotStopWithWorld(bool refreshed) {
    RobotFixture env;
    const auto mission = robotMission(env.operation);
    auto robot = env.builder(mission).open(robotLimits, env.operation).robot.value();
    env.start(robot);
    env.admit(robot);
    env.apply(robot, env.target, env.proposal(robot, env.target));
    env.apply(robot, env.target, env.proposal(robot, env.target));
    require(env.target.snapshot().owner && robot.cancelAction(env.work) == DecisionStatus::ready,
            "stop waits for a moving body that still owns its lease");
    require(robot.nextAction(env.operation).status == DecisionStatus::ready
                && robot.navigation()->stopping,
            "stop order requests interruption from the existing authority");
    const auto command = env.proposal(robot, env.target);
    require(command.kind() == MovementCommandKind::interrupt, "physical stop command expected");
    const auto stale = ExecutionReceipt{
        command.execution(), command.sequence() + 1, ExecutionReceiptStatus::unknown, {}, {}};
    require(robot.receiveMovement(stale, env.work).status == DecisionStatus::invalidInput
                && robot.pendingMovement() && !robot.navigation()->awaitingMissionReceipt,
            "a stale receipt preserves the pending interruption");
    const auto unknown = ExecutionReceipt{
        command.execution(), command.sequence(), ExecutionReceiptStatus::unknown, {}, {}};
    require(robot.receiveMovement(unknown, env.work).status == DecisionStatus::ready
                && !robot.navigation()->awaitingMissionReceipt
                && robot.resumeAction(env.work) == DecisionStatus::refused,
            "an unknown receipt holds the authority and prevents resumption");
    env.apply(robot, env.target, command);
    env.finishMotion(robot, env.target);
    require(robot.navigation()->execution->phase == ExecutionPhase::interrupted
                && env.target.snapshot().state.velocity == Vec3{} && !env.target.snapshot().owner,
            "applied stop establishes observed release");
    const auto proof = robot.stopped();
    require(proof && proof->executionRevision() == command.execution(),
            "the facade lends the existing confirmed stop proof by value");
    require(robot.nextAction(env.operation).status == DecisionStatus::ready && !robot.navigation()
                && robot.advance({}, env.operation).event == robotStopped,
            "only then does the mission receive the stop result");
    const auto stopped = env.target.snapshot().state;
    if (refreshed) {
        ++env.fixture.current->version.revision;
        ++env.fixture.snapshot->version.revision;
    } else {
        env.host->stopped = RobotStoppedStart{*proof, {}};
        env.host->executionIdentity = 805;
    }
    ++env.host->revisions.source.revision;
    ++env.host->revisions.graph.revision;
    ++env.host->revisions.request.revision;
    require(robot.resumeAction(env.work) == DecisionStatus::ready,
            "resume from the acknowledged stop");
    env.admit(robot);
    const auto resumed = env.proposal(robot, env.target);
    require(resumed.execution().identity == (refreshed ? command.execution().identity : 805)
                && resumed.execution().revision > command.execution().revision
                && resumed.before().state == stopped
                && resumed.before().source == env.fixture.current->revision(),
            "a new grant starts from the stopped state and the new world revision");
    env.apply(robot, env.target, resumed);
    env.finishMotion(robot, env.target);
    require(robot.nextAction(env.operation).status == DecisionStatus::ready
                && robot.advance({}, env.operation).state == robotDone,
            "the restarted physical route reaches the mission goal");
}

void robotStop() {
    robotStopWithWorld(false);
    robotStopWithWorld(true);
}

void robotResources() {
    RobotFixture env;
    const auto mission = robotMission(env.operation);
    auto capped = robotLimits;
    capped.maximumBytes = 1;
    require(env.builder(mission).open(capped, env.operation).status == DecisionStatus::memoryLimit,
            "robot setup uses its explicit resident byte cap");
    auto robot = env.builder(mission).open(robotLimits, env.operation).robot.value();
    env.start(robot);
    require(robot.nextAction(env.operation).status == DecisionStatus::ready,
            "start the scoped action before asking for observation");
    const auto first = robot.navigation()->ticket;
    env.host->waiting = true;
    require(robot.nextAction(env.operation).status == DecisionStatus::waitingForObservation
                && robot.navigation()->ticket == first && !robot.navigation()->planning,
            "missing observations preserve the issued action and all motion state");
    require(robot.cancelAction(env.work) == DecisionStatus::ready
                && robot.nextAction(env.operation).status == DecisionStatus::ready
                && robot.nextAction(env.operation).status == DecisionStatus::ready
                && robot.advance({}, env.operation).event == robotStopped
                && env.host->requests == 1,
            "cancel during resolution needs neither a fresh query nor a movement command");
    env.host->waiting = false;
    require(robot.resumeAction(env.work) == DecisionStatus::ready,
            "explicitly resume the cancelled plan");
    env.admit(robot);
    require(robot.navigation()->ticket.attempt > first.attempt && env.host->requests == 2,
            "resumption uses a fresh observation and attempt");
    env.finishMotion(robot, env.target);
    WorkBudget denied(1);
    WorkContext operation{denied, env.fixture.memory};
    require(robot.nextAction(operation).status == DecisionStatus::workLimit
                && robot.navigation()->awaitingMissionReceipt && !robot.pendingMovement()
                && robot.advance({}, env.operation).outcome == MissionOutcome::idle,
            "logical work refusal preserves confirmed effects without publishing twice");
    require(robot.nextAction(env.operation).status == DecisionStatus::ready
                && robot.advance({}, env.operation).state == robotDone,
            "a funded call finishes the already-confirmed movement");
}

void robotIsolation(bool standard = false) {
    RobotFixture env;
    auto otherWorld = env.fixture.world(1, false);
    auto otherSnapshot = env.fixture.world(1, false);
    otherWorld->body = otherSnapshot->body = {2};
    otherWorld->version = otherSnapshot->version = {8, 1};
    ForceHost target(*otherWorld, env.contacts, {2}, env.fixture.initial, forceSettings(true));
    auto otherHost = std::make_shared<RobotProbe>(env.fixture, target);
    otherHost->current = otherWorld;
    otherHost->snapshot = otherSnapshot;
    otherHost->revisions = {{23, 1}, {43, 1}, {44, 1}};
    if (standard) {
        auto a = startJourney(env);
        auto b = journeyBuilder(env, 801, {2})
                     .host(otherHost)
                     .navigateTo(robotGoalKey, journeyLimits, env.operation)
                     .journey.value();
        const auto ca = nextJourneyCommand(a, env.target, env.operation);
        const auto cb = nextJourneyCommand(b, target, env.operation);
        auto receipt = env.target.submit(ca, env.operation);
        require(b.receiveMovement(receipt, env.work).status == DecisionStatus::invalidInput
                    && b.pendingMovement()->execution() == cb.execution()
                    && a.receiveMovement(receipt, env.work).status == DecisionStatus::ready
                    && b.receiveMovement(target.submit(cb, env.operation), env.work).status
                           == DecisionStatus::ready,
                "two journeys isolate commands on shared geometry");
        a.cancel();
        for (unsigned i = 0; i < 1000 && (!a.finished() || !b.finished()); ++i) {
            if (!a.finished())
                driveJourney(a, env.target, env.operation);
            if (!b.finished())
                driveJourney(b, target, env.operation);
        }
        require(a.stopped() && b.arrival() && b.arrival()->body.value == 2
                    && a.phase() == RobotJourneyPhase::cancelled
                    && b.phase() == RobotJourneyPhase::arrived,
                "one cancellation leaves the second body's destination intact");
        return;
    }
    const auto mission = robotMission(env.operation);
    auto first = env.builder(mission, 800).open(robotLimits, env.operation).robot.value();
    auto second = env.builder(mission, 801, {2})
                      .host(otherHost)
                      .open(robotLimits, env.operation)
                      .robot.value();
    env.start(first);
    env.start(second);
    env.admit(first);
    env.admit(second);
    const auto firstCommand = env.proposal(first, env.target);
    const auto otherCommand = env.proposal(second, target, {2});
    require(firstCommand.execution() != otherCommand.execution()
                && firstCommand.before().body.value != otherCommand.before().body.value,
            "independent robots never share an execution identity or body");
    const auto firstReceipt = env.target.submit(firstCommand, env.operation);
    require(second.receiveMovement(firstReceipt, env.work).status == DecisionStatus::invalidInput
                && second.pendingMovement()->execution() == otherCommand.execution(),
            "first owner's receipt cannot release the second owner's command");
    require(first.receiveMovement(firstReceipt, env.work).status == DecisionStatus::ready,
            "the original owner can apply its correlated receipt");
    env.apply(second, target, otherCommand);
    env.finishMotion(first, env.target);
    env.finishMotion(second, target, {2});
    require(first.nextAction(env.operation).status == DecisionStatus::ready
                && second.nextAction(env.operation).status == DecisionStatus::ready
                && first.advance({}, env.operation).state == robotDone
                && second.advance({}, env.operation).state == robotDone,
            "shared definitions allow independent mission and movement completion");
}

struct ParityRobotHost final : RobotHost {
    ParityRobotHost(MobileFixture& fixture, ForceHost& target) : fixture(fixture), target(target) {}

    ConditionReading
    read(PredicateId predicate, const MissionObservationView& view, WorkContext& context) override {
        require(predicate == PredicateId{3} && view.event.id == robotGo, "parity input");
        const auto value = view.instance.fact(robotAllowed, context.work);
        if (value.status != DecisionStatus::ready)
            return {value.status, {}};
        return {DecisionStatus::ready,
                !value.value                         ? ConditionTruth::unknown
                : *value.value == MissionValue{true} ? ConditionTruth::trueValue
                                                     : ConditionTruth::falseValue};
    }

    RobotNavigationInput resolveNavigation(const MissionActionOrder& order,
                                           MovementBody body,
                                           WorkContext& context) override {
        require(order.action == robotMove && order.input == robotGoalKey && body.value == 1,
                "parity action");
        if (!context.work.consume(1))
            return {DecisionStatus::workLimit, {}};
        if (waiting)
            return {DecisionStatus::waitingForObservation, {}};
        if (recorded && !context.work.consume(1))
            return {DecisionStatus::workLimit, {}};
        const auto observation = recorded ? *recorded : target.observe(body, context);
        return {DecisionStatus::ready,
                RobotNavigationRequest{fixture.current,
                                       fixture.snapshot,
                                       observation,
                                       {observation.state, {}},
                                       {fixture.source->states.back(), {}},
                                       {{22, 1}, {900, 1}, {17, 1}},
                                       500,
                                       {}}};
    }

    MobileFixture& fixture;
    ForceHost& target;
    bool waiting{true};
    std::optional<MovementObservation> recorded;
};

const char* traceCommand(MovementCommandKind kind) {
    switch (kind) {
        case MovementCommandKind::begin:
            return "BEGIN";
        case MovementCommandKind::advance:
            return "ADVANCE";
        case MovementCommandKind::interrupt:
            return "INTERRUPT";
        case MovementCommandKind::transition:
            return "TRANSITION";
        case MovementCommandKind::retarget:
            return "RETARGET";
    }
    throw std::runtime_error("Unknown parity command");
}

void traceReceipt(const MovementCommand& command, const MovementObservation& observation) {
    std::printf("rgn-mission %s %llu %lld %lld %d\n",
                traceCommand(command.kind()),
                static_cast<unsigned long long>(command.sequence()),
                std::llround(observation.state.position.x * 1'000'000),
                std::llround(observation.time * 1'000'000),
                observation.owner ? 0 : 1);
}

void robotParity(bool standard = false,
                 bool measure = false,
                 rgn_tests::RobotTraceTrial* trace = nullptr,
                 std::string_view calibrationMode = {}) {
    using Trial = rgn_tests::RobotTraceTrial;
    using Clock = std::chrono::steady_clock;
    const auto start = Clock::now();
    const auto cpu = std::clock();
    const auto elapsed = [&] {
        return std::chrono::duration_cast<MissionTime>(Clock::now() - start).count();
    };
    std::int64_t firstCommand{}, firstMotion{};
    MobileFixture fixture(searchAlgorithms::lpaStar);
    if (trace && trace->replay)
        trace->decode();
    fixture.source->duration = trace ? trace->duration : 1;
    const auto origin = trace ? trace->origin : 0;
    for (std::size_t index = 0; index < fixture.source->states.size(); ++index)
        fixture.source->states[index] = {
            {origin + fixture.source->duration * static_cast<double>(index), 0, 0},
            {1, 0, 0},
            {},
            0};
    fixture.source->model =
        MovementBuilder()
            .kinematics(Trial::limits, MovementMetric::spatial)
            .objective(trace && trace->changeCommand ? MovementObjective{2, 2, 3}
                                                     : Trial::objective)
            .contacts(MovementContact::endpointSupport, EndpointSupport::forbidden)
            .velocityTransfer(std::nullopt)
            .controlAcceleration(std::nullopt)
            .build({4, 1})
            .model;
    require(fixture.source->model != nullptr, "declared parity movement");
    for (auto* world : {fixture.current.get(), fixture.snapshot.get()}) {
        world->version = {7, 2};
        world->field = {};
        world->plane = trace ? trace->floor : -100;
    }
    WorkBudget work(credits);
    WorkContext operation{work, fixture.memory};
    const auto navigation = NavigationBuilder()
                                .configuration(fixture.config)
                                .source(fixture.source, {0}, {2})
                                .search(std::make_shared<IncrementalSearchRegistry>())
                                .capture(contextLimits, work, fixture.memory);
    require(navigation.context.has_value(), "parity context");
    Contacts contacts(true);
    ForceHost target(
        *fixture.current, contacts, {1}, fixture.source->states.front(), forceSettings(true));
    auto host = std::make_shared<ParityRobotHost>(fixture, target);
    if (trace && !trace->automatic)
        trace->prepare(fixture.config, forceSettings(true));
    constexpr unsigned maximumPolls = 64;
    if (standard) {
        auto trip = RobotBuilder(800, {1})
                        .usingProfile({fixture.config, fixture.config})
                        .in(*navigation.context)
                        .host(host)
                        .navigateTo(robotGoalKey, journeyLimits, operation)
                        .journey.value();
        // The separate simulation takes only the initial scene. Once commands
        // change, every observation and receipt must come from the new plant.
        const bool simulate = trace && trace->simulationStep.has_value();
        if (trace && trace->replay && !simulate) {
            trace->verify(trip, operation, host->waiting, host->recorded);
            require(target.appliedCommands == 0 && target.physicsSteps == 0,
                    "observation replay cannot move the body");
            return;
        }
        if (trace && trace->fault) {
            trace->exercise(trip,
                            target,
                            fixture.current->version,
                            host->waiting,
                            operation,
                            robotStep,
                            maximumPolls);
            return;
        }
        auto* writer = trace && trace->writer ? &*trace->writer : nullptr;
        constexpr SourceRevision setup{25, 1};
        std::optional<MovementCalibration> calibration;
        WorkBudget diagnostic(credits);
        WorkContext samples{diagnostic, fixture.memory};
        CalibrationDetail detail;
        const bool detailed = calibrationMode == "robot-calibration-detail";
        bool available = false;
        for (unsigned i = 0; i < (simulate ? 2 * maximumPolls : maximumPolls) && !trip.finished();
             ++i) {
            RobotTraceTick input{MissionTime{i},
                                 target.observe({1}, operation),
                                 simulate ? *trace->simulationStep : robotStep,
                                 work.limit() - work.used()};
            if (available)
                input.events = {&Trial::available, 1};
            available = false;
            const auto next = trip.tick(input.now, input.observation, input.step, operation);
            if (writer)
                writer->tick(input, next, trip.problem());
            if (next.status == DecisionStatus::waitingForObservation) {
                available = true;
                host->waiting = false;
                continue;
            }
            require(next.status == DecisionStatus::ready, "standard parity tick");
            if (next.command) {
                if (!firstCommand)
                    firstCommand = elapsed();
                std::optional<CalibrationCommand> pair;
                if (!calibrationMode.empty()
                    && next.command->kind() == MovementCommandKind::advance) {
                    const auto& command = *next.command;
                    const auto& candidate = command.candidate();
                    if (!calibration)
                        calibration.emplace(CalibrationDomain{command.before().body,
                                                              command.before().source,
                                                              candidate.modelRevision(),
                                                              setup},
                                            command.execution(),
                                            CalibrationSettings{64, 3, 3, 1e-8, 1e-8, 1e-8, {}});
                    const auto a = command.model()->sampleInWorld(
                        candidate, command.begin(), *fixture.current, samples);
                    const auto b = command.model()->sampleInWorld(
                        candidate, command.end(), *fixture.current, samples);
                    require(a.status == MovementStatus::ready && b.status == MovementStatus::ready,
                            "capture already planned interval in the live world");
                    pair = CalibrationCommand::from(command,
                                                    setup,
                                                    {a.sample.position,
                                                     b.sample.position,
                                                     a.sample.velocity,
                                                     b.sample.velocity});
                }
                auto receipt = target.submit(*next.command, operation);
                if (writer && trace->loseReceipt && next.command->sequence() == 1) {
                    const ExecutionReceipt unknown{receipt.execution,
                                                   receipt.sequence,
                                                   ExecutionReceiptStatus::unknown,
                                                   {},
                                                   {}};
                    const auto grant = work.limit() - work.used();
                    const auto pending = trip.receiveMovement(unknown, work);
                    writer->receipt({unknown, grant}, pending);
                    require(trip.pendingMovement(), "unknown receipt retains the command");
                    receipt = target.reconcile(receipt.execution, receipt.sequence, operation);
                }
                const auto grant = work.limit() - work.used();
                const auto update = trip.receiveMovement(receipt, work);
                if (writer)
                    writer->receipt({receipt, grant}, update);
                require(update.status == DecisionStatus::ready && receipt.observation,
                        "standard parity receipt");
                if (pair) {
                    require(update.update
                                && calibration->observe(*pair,
                                                        receipt,
                                                        update.update->event,
                                                        diagnostic,
                                                        detailed ? &detail : nullptr)
                                       == CalibrationStatus::accepted,
                            "calibrate confirmed advance under an independent grant");
                    if (detailed)
                        require(detail.reading(CalibrationMetric::drift) == 0.
                                    && !detail.reading(CalibrationMetric::latency),
                                "no invented application time");
                }
                if (!firstMotion && receipt.observation->state.position.x != origin)
                    firstMotion = elapsed();
                if (!measure && !trace)
                    traceReceipt(*next.command, *receipt.observation);
            }
        }
        require(trip.phase() == RobotJourneyPhase::arrived && trip.arrival()
                    && !trip.arrival()->owner,
                "parity requires retained terminal proof");
        if (simulate) {
            const auto observed = *trip.arrival();
            const auto& goal = fixture.source->states.back();
            const auto& tolerances = fixture.config.values().execution;
            const auto position = (observed.state.position - goal.position).length();
            const auto velocity = (observed.state.velocity - goal.velocity).length();
            const auto timing = std::abs(observed.time - 2 * trace->duration);
            std::printf(
                "arrival errors position %.17g velocity %.17g time %.17g, host %llu support %d, effects %llu steps %llu\n",
                position,
                velocity,
                timing,
                (unsigned long long)observed.state.hostState,
                int(observed.state.support.has_value()),
                (unsigned long long)target.appliedCommands,
                (unsigned long long)target.physicsSteps);
            require(
                position <= tolerances.positionTolerance && velocity <= tolerances.velocityTolerance
                    && timing <= tolerances.timeTolerance && observed.state.support == goal.support
                    && observed.state.hostState == goal.hostState,
                "fresh closed-loop simulation arrival");
            trace->effects = target.appliedCommands;
            trace->physicsSteps = target.physicsSteps;
        }
        if (!calibrationMode.empty())
            require(calibration && calibration->report().pairs == 16
                        && calibration->report().metric(CalibrationMetric::drift).fitted == 16
                        && !calibration->report().metric(CalibrationMetric::response).fitted,
                    "constant speed only qualifies drift on all advances");
        if (writer) {
            trace->status = writer->finish(trip);
            trace->written = writer->bytes().size();
        }
        if (measure) {
            std::printf("sample %lld %lld %lld %.9f %zu %zu %llu %zu\n",
                        (long long)firstCommand,
                        (long long)firstMotion,
                        (long long)elapsed(),
                        double(std::clock() - cpu) / CLOCKS_PER_SEC,
                        fixture.memory.allocations,
                        fixture.memory.peak,
                        (unsigned long long)work.used(),
                        trace ? trace->written : std::size_t{0});
        } else if (!trace)
            std::puts("rgn-mission DONE");
        return;
    }
    const auto guard = ConditionBuilder({2, 2, 4096}, work, fixture.memory).test({3}).build();
    const auto mission = robotMission(operation, false, robotBodyResource, guard.condition);
    auto robot = RobotBuilder(800, {1})
                     .mission(mission)
                     .usingProfile({fixture.config, fixture.config})
                     .in(*navigation.context)
                     .host(host)
                     .navigationActions(robotActions, robotBodyResource)
                     .open(robotLimits, operation)
                     .robot.value();
    require(robot.post({robotGo, {}}, work) == MissionPostStatus::accepted
                && robot.advance({}, operation).status == DecisionStatus::waitingForObservation,
            "parity waits for observation");
    require(robot.setFact({robotAllowed, MissionValue{true}}, work) == DecisionStatus::ready
                && robot.advance(MissionTime{1}, operation).state == robotMoving,
            "parity commits fresh observation");
    require(robot.nextAction(operation).status == DecisionStatus::ready
                && robot.nextAction(operation).status == DecisionStatus::waitingForObservation,
            "parity waits for route input");
    host->waiting = false;
    for (unsigned count = 0; count < maximumPolls; ++count) {
        const auto poll = robot.nextAction(operation);
        if (poll.status != DecisionStatus::ready
            || poll.navigation.issue != NavigationIssue::none) {
            const auto current = robot.navigation();
            std::fprintf(
                stderr,
                "parity poll=%u status=%d issue=%d source=%d movement=%d refusal=%d search=%d\n",
                count,
                int(poll.status),
                int(poll.navigation.issue),
                int(poll.navigation.source),
                int(poll.navigation.movement),
                int(poll.navigation.refusal),
                current && current->planning ? int(current->planning->search.search.status) : -1);
        }
        require(poll.status == DecisionStatus::ready
                    && poll.navigation.issue == NavigationIssue::none,
                "parity planning");
        if (const auto current = robot.navigation(); current && current->execution)
            break;
    }
    for (unsigned count = 0; count < maximumPolls; ++count) {
        const auto proposal =
            robot.proposeMovement(target.observe({1}, operation), robotStep, work);
        require(proposal.status == DecisionStatus::ready && proposal.proposal
                    && proposal.proposal->command,
                "parity proposal");
        const auto& command = *proposal.proposal->command;
        const auto receipt = target.submit(command, operation);
        require(robot.receiveMovement(receipt, work).status == DecisionStatus::ready
                    && receipt.observation,
                "parity receipt");
        const auto& observation = *receipt.observation;
        traceReceipt(command, observation);
        if (robot.navigation()->awaitingMissionReceipt) {
            require(!observation.owner && !robot.pendingMovement() && robot.arrival()
                        && robot.nextAction(operation).status == DecisionStatus::ready
                        && robot.advance(MissionTime{2}, operation).state == robotDone,
                    "parity terminal release");
            std::puts("rgn-mission DONE");
            return;
        }
    }
    throw std::runtime_error("parity movement exceeded its fixture limit");
}
}
int main(int argc, char** argv) {
    try {
        require(argc >= 2, "one session category");
        const std::string_view category = argv[1];
        if (category == "robot-drone") {
            droneContracts();
            return 0;
        }
        if (category.starts_with("robot-trace-") && category != "robot-trace-off"
            && category != "robot-trace-on") {
            rgn_tests::robotTraceContracts(argc, argv, [](rgn_tests::RobotTraceTrial& trial) {
                robotParity(true, false, &trial);
            });
            return 0;
        }
        const bool calibrating =
            category == "robot-calibration" || category == "robot-calibration-detail";
        if (calibrating || category == "profile" || category == "profile-dstar"
            || category == "profile-original" || category == "robot-latency"
            || category == "robot-manual" || category == "robot-standard"
            || category == "robot-trace-off" || category == "robot-trace-on") {
            require(argc == 3, "explicit profile repetitions");
            unsigned count{};
            const std::string_view value = argv[2];
            const auto parsed = std::from_chars(value.data(), value.data() + value.size(), count);
            require(parsed.ec == std::errc{} && parsed.ptr == value.data() + value.size()
                        && count > 0,
                    "positive profile count");
            if (calibrating || category == "robot-trace-off" || category == "robot-trace-on") {
                std::array<std::byte, 32768> storage;
                for (unsigned i = 0; i < count; ++i) {
                    rgn_tests::RobotTraceTrial trial{storage};
                    const bool capture = category == "robot-trace-on";
                    robotParity(true,
                                true,
                                capture ? &trial : nullptr,
                                calibrating ? category : std::string_view{});
                    require(!capture || trial.status == RobotTraceStatus::complete,
                            "measured trace complete");
                }
                return 0;
            }
            if (category == "robot-manual" || category == "robot-standard") {
                for (unsigned i = 0; i < count; ++i) {
                    for (bool flight : {false, true})
                        if (category == "robot-manual")
                            manualJourney(flight);
                        else
                            standardJourney(flight, true);
                }
                return 0;
            }
            if (category == "robot-latency") {
                for (unsigned i = 0; i < count; ++i)
                    robotArrival(true);
                return 0;
            }
            const auto strategy = category == "profile-original" ? searchAlgorithms::dStar
                                  : category == "profile-dstar"  ? searchAlgorithms::dStarLite
                                                                 : searchAlgorithms::lpaStar;
            for (unsigned i = 0; i < count; ++i)
                native(strategy);
            return 0;
        }
        require(argc == 2, "one session category");
        if (category == "robot-journey-arrival") {
            standardJourney(false);
            standardJourney(true);
        } else if (category == "robot-journey-receipts")
            journeyReceipts();
        else if (category == "robot-journey-cancel")
            journeyCancellation();
        else if (category == "robot-journey-refusal")
            journeyLimitsAndRefusal();
        else if (category == "robot-journey-isolation")
            robotIsolation(true);
        else if (category == "robot-journey-parity")
            robotParity(true);
        else if (category == "robot-profile")
            robotProfile();
        else if (category == "robot-arrival")
            robotArrival();
        else if (category == "robot-stop")
            robotStop();
        else if (category == "robot-resources")
            robotResources();
        else if (category == "robot-isolation")
            robotIsolation();
        else if (category == "robot-parity")
            robotParity();
        else if (category == "restart-values")
            restartValues();
        else if (category == "restart-authority")
            restartAuthority();
        else if (category == "restart-journeys")
            restartJourneys();
        else if (category == "restart-resources")
            restartResources();
        else if (category == "restart-epochs")
            restartEpochs();
        else if (category == "context-composition")
            contextComposition();
        else if (category == "context-ownership")
            contextOwnership();
        else if (category == "context-validity")
            contextValidity();
        else if (category == "context-resources")
            contextResources();
        else if (category == "context-execution")
            contextExecution();
        else if (category == "agent-composition")
            agentComposition();
        else if (category == "agent-ownership")
            agentOwnership();
        else if (category == "agent-validity")
            agentValidity();
        else if (category == "agent-resources")
            agentResources();
        else if (category == "agent-execution")
            agentExecution();
        else if (category == "native")
            native();
        else if (category == "native-dstar")
            native(searchAlgorithms::dStarLite);
        else if (category == "selection")
            selection();
        else if (category == "ownership")
            ownership();
        else if (category == "native-original")
            native(searchAlgorithms::dStar);
        else if (category == "mobile-original")
            mobileNative(searchAlgorithms::dStar);
        else if (category == "mobile-native")
            mobileNative();
        else if (category == "mobile-identities")
            mobileIdentities();
        else if (category == "mobile-resources")
            mobileResources();
        else if (category == "mobile-authority")
            mobileAuthority();
        else if (category == "mobile-composition")
            mobileComposition();
        else if (category == "stop-canonical")
            stoppedCanonical();
        else if (category == "stop-connector") {
            stoppedConnector();
            staleStoppedConnector();
        } else if (category == "stop-reopened")
            stoppedConnector(true);
        else if (category == "stop-refresh")
            stoppedRefresh();
        else if (category == "authority")
            authority();
        else if (category == "resources")
            resources();
        else
            throw std::runtime_error("unknown category");
        std::printf("navigation session %s: passed\n", argv[1]);
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "navigation session: %s\n", error.what());
        return 1;
    }
}
