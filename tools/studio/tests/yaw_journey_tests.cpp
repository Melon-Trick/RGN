// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "yaw_execution_model.h"
#include "navigation/journey.h"
#include <array>
#include <bit>
#include <cstdio>
#include <stdexcept>
#include <string_view>

namespace {
using namespace rgn;
using namespace rgn::studio;
using namespace rgn::studio::simulation;
using rgn::studio::tests::YawExecutionModel;

constexpr MovementBody body{1};
constexpr SourceRevision worldRevision{320, 1}, queryRevision{321, 1}, authority{322, 1};
constexpr YawActuatorSettings angular{YawChart::direct, 4, 16};
constexpr double duration = 2, step = .25;
constexpr std::size_t bytes = 1 << 20;
constexpr std::uint64_t credits = 1 << 20;
constexpr std::array durations{duration};
constexpr std::array variants{VolumeMovementVariant{{}, 0},
                              VolumeMovementVariant{{}, std::bit_cast<std::uint64_t>(-1.)}};

void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}

Aabb box(Vec3 low, Vec3 high) {
    return *Aabb::fromCorners(low, high);
}

BodyBoxes shape() {
    const std::array parts{box({-.125, -.125, -.125}, {.125, .125, .125}),
                           box({.875, -.125, -.125}, {1.125, .125, .125})};
    return BodyBoxes(parts, sizeof(parts));
}

MovementState pose(bool ground, double z, const VolumeMovementVariant& variant = variants[0]) {
    return {{0, ground ? .125 : 3., z},
            variant.velocity,
            ground ? std::optional{MovementSupport{1}} : std::nullopt,
            variant.hostState};
}

PreviewDefinition definition(bool ground) {
    auto result = ground ? defaultPreview() : defaultVolumePreview();
    result.origin = {};
    result.spawn = pose(ground, -2).position;
    result.goal = pose(ground, 2).position;
    result.body = shape();
    result.localBounds = box({-3, -1, -4}, {3, 6, 4});
    result.platforms = ground ? std::vector{box({-2, -.5, -3}, {2, 0, 3})} : std::vector<Aabb>{};
    const auto y = result.spawn.y;
    result.obstacles = {box({.9375, y - .0625, -.0625}, {1.0625, y + .0625, .0625})};
    if (result.volume)
        // The obstacle lies outside the provider's center domain but inside
        // the domain of the physical footprint. Both use the same scene solids.
        result.volume->bounds = box({-.5, 2, -3}, {.5, 4, 3});
    return result;
}

struct OfferedGroundPoses final : GroundStateSampler {
    const SceneWorld& world;
    std::span<const VolumeMovementVariant> allowed;
    OfferedGroundPoses(const SceneWorld& world, std::span<const VolumeMovementVariant> allowed)
        : world(world), allowed(allowed) {}
    SourceRevision revision() const noexcept override {
        return world.revision();
    }
    SearchSourceStatus sample(const GroundMesh& mesh,
                              std::uint32_t polygon,
                              Vec3 local,
                              GroundStateSink& sink,
                              WorkContext& context) override {
        if (!context.work.consume(1))
            return SearchSourceStatus::workLimit;
        if (polygon != 0 || local != mesh.polygons().front().center)
            return SearchSourceStatus::ready;
        for (const auto& variant : allowed)
            if (!sink.offer(pose(true, 0, variant)))
                return SearchSourceStatus::invalid;
        return SearchSourceStatus::ready;
    }
};

struct Fixture {
    std::pmr::unsynchronized_pool_resource memory;
    RecastGroundBuilder groundBuilder;
    SparseVolumeBuilder volumeBuilder;
    PreviewScene scene;
    SceneWorld world;
    std::shared_ptr<const MovementModel> model = std::make_shared<YawExecutionModel>(angular);
    OfferedGroundPoses sampler;
    SearchRegistry registry;
    NavigationConfiguration config;
    bool ground;

    static NavigationConfiguration configuration() {
        const NavigationSettings values{std::string(searchAlgorithms::aStar),
                                        {128, 256, bytes},
                                        {bytes, 1e-7, 1e-7},
                                        {8, bytes, bytes},
                                        {1e-7, 1e-7, 1e-7, step, bytes},
                                        bytes};
        auto built = NavigationConfigurationBuilder()
                         .common(values, queryRevision)
                         .requestPolicy({})
                         .resolve(queryRevision, 64);
        require(built.configuration.has_value(), "resolve oriented navigation settings");
        return std::move(*built.configuration);
    }
    Fixture(bool ground, std::size_t variantCount = variants.size())
        : scene(definition(ground), {groundBuilder, volumeBuilder}, worldRevision, memory),
          world(makeSceneWorld(
              scene, ground ? defaultJourneySettings() : defaultVolumeJourneySettings(), body)),
          sampler(world, std::span(variants).first(variantCount)), config(configuration()),
          ground(ground) {
        world.physics.yaw = YawActuatorProfile{model->revision(), angular};
        // The world clearance is wider than the center domain in Volume.
        world.domain = scene.definition().localBounds;
    }
    NavigationBuild build(WorkBudget& work, std::size_t sourceBytes = bytes) {
        const std::array choices{MovementChoice{model, 4, durations}};
        NavigationBuilder builder;
        builder.body(body, world).configuration(config).search(registry).movements(choices);
        if (ground)
            builder.ground(*scene.ground().mesh, sampler, {8, 4}, {16, sourceBytes});
        else
            builder.volume(*scene.volume().volume, sampler.allowed, {sourceBytes, bytes, 16});
        return builder.build(pose(ground, -2), pose(ground, 2), queryRevision, work, memory);
    }
};

NavigationReport finish(NavigationPlan& plan) {
    auto report = plan.report();
    for (unsigned slice = 0; slice < 32 && report.phase == NavigationPhase::planning; ++slice)
        report = plan.advance(8);
    return report;
}

ForceBodySettings actuatorSettings(bool ground) {
    return {2,
            1000,
            20,
            20,
            1e-7,
            1e-7,
            1e-7,
            bytes,
            ground ? ForceConstraint::support : ForceConstraint::freeSpace,
            1e-7};
}

void journey(bool ground) {
    Fixture fixture(ground);
    WorkBudget work(credits), physical(credits);
    auto built = fixture.build(work);
    require(bool(built.plan), "build oriented navigation through the common builder");
    const auto report = finish(*built.plan);
    require(report.phase == NavigationPhase::ready && built.plan->prepared(),
            "find the oriented detour");
    const auto phases = built.plan->prepared()->phases();
    const auto junction = pose(ground, 0, variants[1]);
    require(phases.size() == 2 && phases.front().candidate.request().terminal == junction
                && phases.back().candidate.request().initial == junction,
            "select the viable variant and preserve its exact physical junction");
    auto execution = built.plan->execution(authority);
    require(execution.has_value(), "transfer the plan to the existing authority");
    ForceHost host(fixture.world, fixture.world, body, pose(ground, -2), actuatorSettings(ground));
    WorkContext context{physical, fixture.memory};
    bool joined = false;
    for (unsigned tick = 0; tick < 32 && execution->report().phase != ExecutionPhase::completed;
         ++tick) {
        const auto command = execution->propose(host.snapshot(), step).command;
        require(command && command->execution() == authority, "one physical owner for both phases");
        if (command->kind() == MovementCommandKind::transition) {
            joined = true;
            require(host.snapshot().state == junction && host.snapshot().owner == authority,
                    "transition begins from the actual oriented junction");
        }
        const auto receipt = host.submit(*command, context);
        require(receipt.status == ExecutionReceiptStatus::applied && receipt.observation
                    && force_detail::sameObservation(*receipt.observation, host.snapshot()),
                "the applied receipt matches the integrated body");
        execution->acknowledge(receipt);
    }
    require(joined && execution->report().phase == ExecutionPhase::completed
                && host.snapshot().state == pose(ground, 2) && !host.snapshot().owner,
            "both phases arrive with the declared terminal angle");
    std::printf("oriented journey ground=%d work=%llu physical=%llu source_peak=%zu\n",
                ground,
                static_cast<unsigned long long>(work.used()),
                static_cast<unsigned long long>(physical.used()),
                report.sourcePeakBytes);
}

void refusals() {
    for (const bool ground : {true, false}) {
        Fixture missing(ground, 1);
        WorkBudget missingWork(credits);
        auto blocked = missing.build(missingWork);
        require(blocked.plan && finish(*blocked.plan).phase == NavigationPhase::failed
                    && !blocked.plan->execution(authority),
                "same scene without the viable orientation grants no authority");

        Fixture fixture(ground);
        WorkBudget noWork(0), enough(credits), staleWork(credits);
        const auto exhausted = fixture.build(noWork);
        require(!exhausted.plan
                    && (exhausted.problem.issue == NavigationIssue::workLimit
                        || exhausted.problem.source == SearchSourceStatus::workLimit),
                "work exhaustion is explicit");
        const auto limited = fixture.build(enough, 0);
        require(!limited.plan && limited.problem.source == SearchSourceStatus::memoryLimit,
                "the source byte limit does not silently discard variants");
        const auto stale = fixture.build(staleWork);
        require(stale.plan && finish(*stale.plan).phase == NavigationPhase::ready,
                "oriented proposal ready before source revision changes");
        auto execution = stale.plan->execution(authority);
        require(execution.has_value(), "transfer the prepared proposal before the edit");
        ++fixture.world.physics.version.revision;
        ForceHost host(
            fixture.world, fixture.world, body, pose(ground, -2), actuatorSettings(ground));
        const auto before = host.snapshot();
        const auto proposal = execution->propose(before, step);
        require(!proposal.command
                    && proposal.update.report.problem.movement == MovementStatus::stale
                    && !before.owner && force_detail::sameObservation(before, host.snapshot()),
                "an expired proposal cannot engage the actuator or change its pose");
    }
}

JourneySettings orientedProfile(bool ground) {
    auto settings = ground ? defaultJourneySettings() : defaultVolumeJourneySettings();
    settings.smoothing.enabled = false;
    settings.following.enabled = false;
    settings.gaze.reset();
    settings.physicalStep = settings.execution.maximumStep = step;
    settings.orientation =
        OrientedJourneySettings{"host.cubic-yaw",
                                std::make_shared<YawExecutionModel>(angular),
                                angular,
                                duration,
                                4,
                                variants[0].hostState,
                                ground ? variants[1].hostState : variants[0].hostState,
                                ground ? std::vector{variants[0].hostState, variants[1].hostState}
                                       : std::vector<std::uint64_t>{}};
    if (settings.volume)
        settings.volume->variants.assign(variants.begin(), variants.end());
    return settings;
}

void mixedOrientationRefusal() {
    RecastGroundBuilder groundBuilder;
    SparseVolumeBuilder volumeBuilder;
    SceneBuilders builders{groundBuilder, volumeBuilder};
    const auto draft = defaultMixedPreview();
    auto& memory = *std::pmr::new_delete_resource();
    PreviewScene scene(draft, builders, worldRevision, memory);
    auto settings = defaultMixedJourneySettings();
    settings.smoothing.enabled = false;
    settings.following.enabled = false;
    settings.resumeAfterDeviation = false;
    settings.rerouteAfterExternalRefusal = false;
    SceneJourney journey(scene, builders, settings, body, memory);
    const auto before = journey.view().observation;
    settings.orientation = orientedProfile(false).orientation;
    require(!journey.requestEdit(draft, settings)
                && journey.editReport().phase == EditPhase::refused
                && journey.editReport().issue == EditIssue::settings,
            "the mixed Studio host refuses a yaw profile before publication");
    journey.frame(0);
    require(!before.owner && force_detail::sameObservation(before, journey.view().observation)
                && journey.physicalUsed() == 0,
            "incompatible orientation keeps the same scene, pose and unclaimed authority");
}

void play(SceneJourney& journey, JourneyAction plan, const MovementState& terminal) {
    require(journey.request(plan), "Studio queues the oriented plan");
    journey.frame(0);
    bool oriented{};
    std::optional<SourceRevision> owner;
    for (unsigned tick = 0; tick < 128 && journey.phase() != JourneyPhase::arrived; ++tick) {
        if (journey.phase() == JourneyPhase::failed)
            throw std::runtime_error(std::string(journey.problem()));
        journey.step();
        const auto observation = journey.view().observation;
        if (!observation.owner)
            continue;
        if (!owner)
            owner = observation.owner;
        require(owner == observation.owner && journey.currentModel() == "host.cubic-yaw",
                "the Studio controller retains the same authority and shows the host key");
        oriented = oriented || observation.state.hostState != 0;
        const auto before = observation.version;
        require(!journey.disturb({.125, 0, 0}) && journey.view().observation.version == before,
                "the angular actuator refuses an unmodeled impulse");
    }
    require(journey.phase() == JourneyPhase::arrived && oriented
                && journey.view().observation.state == terminal
                && !journey.view().observation.owner,
            "the Studio route observes and arrives with the configured orientation");
    const auto heading = journey.view().observedHeading;
    const auto axis = terminal.hostState == 0 ? Vec3{1, 0, 0} : Vec3{0, 0, 1};
    require(heading && heading->rotate({1, 0, 0}) == axis,
            "the viewport receives the same heading as the observed token");
}

void studioJourney() {
    for (const bool ground : {true, false}) {
        RecastGroundBuilder groundBuilder;
        SparseVolumeBuilder volumeBuilder;
        SceneBuilders builders{groundBuilder, volumeBuilder};
        auto draft = definition(ground);
        if (ground)
            draft.obstacles.clear();
        auto& memory = *std::pmr::new_delete_resource();
        PreviewScene scene(draft, builders, worldRevision, memory);
        SceneJourney journey(scene, builders, orientedProfile(ground), body, memory);
        require(journey.view().observation.state == pose(ground, -2), "oriented spawn is observed");
        play(journey, JourneyAction::planForward, pose(ground, 2, variants[ground ? 1 : 0]));
        play(journey, JourneyAction::planReverse, pose(ground, -2));
    }
}

void studioPublication() {
    RecastGroundBuilder groundBuilder;
    SparseVolumeBuilder volumeBuilder;
    SceneBuilders builders{groundBuilder, volumeBuilder};
    auto draft = definition(true);
    draft.obstacles.clear();
    auto& memory = *std::pmr::new_delete_resource();
    PreviewScene scene(draft, builders, worldRevision, memory);
    const auto profile = orientedProfile(true);
    SceneJourney journey(scene, builders, profile, body, memory);
    play(journey, JourneyAction::planForward, pose(true, 2, variants[1]));
    const auto stopped = journey.view().observation;
    auto obstructed = draft;
    obstructed.obstacles = {box({-.0625, .0625, 2.9375}, {.0625, .1875, 3.0625})};
    require(journey.requestEdit(obstructed, profile), "queue an oriented collision edit");
    journey.frame(0);
    require(journey.editReport().issue == EditIssue::collision
                && force_detail::sameObservation(stopped, journey.view().observation),
            "a replacement obstacle touching only the rotated part cannot publish");

    auto changedChart = profile;
    changedChart.orientation->actuator.chart = YawChart::opposite;
    require(journey.requestEdit(draft, changedChart), "queue an incompatible chart edit");
    journey.frame(0);
    require(journey.editReport().issue == EditIssue::bodyState
                && force_detail::sameObservation(stopped, journey.view().observation),
            "a replacement chart cannot reinterpret the observed token");

    require(journey.requestEdit(draft, profile), "queue compatible oriented scene");
    journey.frame(0);
    const auto published = journey.view().observation;
    require(journey.editReport().phase == EditPhase::published
                && published.source.revision == stopped.source.revision + 1
                && published.state == stopped.state && published.time == stopped.time,
            "compatible publication preserves the complete oriented pose and time");
    play(journey, JourneyAction::planReverse, pose(true, -2));
}
}

int main(int argc, char** argv) {
    try {
        require(argc == 2, "expected an oriented journey category");
        const std::string_view category(argv[1]);
        if (category == "ground")
            journey(true);
        else if (category == "volume")
            journey(false);
        else if (category == "refusals") {
            refusals();
            mixedOrientationRefusal();
        } else if (category == "studio")
            studioJourney();
        else if (category == "publication")
            studioPublication();
        else
            throw std::invalid_argument("unknown oriented journey category");
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "%s\n", error.what());
        return 1;
    }
}
