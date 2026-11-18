// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "application/scenario.h"
#include "navigation/journey.h"
#include <algorithm>
#include <charconv>
#include <cstdio>
#include <stdexcept>

namespace {
using namespace rgn;
using namespace rgn::studio;
const RecastGroundBuilder builder;
const SparseVolumeBuilder volumeBuilder;
void require(bool value, const char* text) {
    if (!value)
        throw std::runtime_error(text);
}
struct Memory final : std::pmr::memory_resource {
    bool refuse{};
    std::size_t live{}, peak{};
    void* do_allocate(std::size_t n, std::size_t a) override {
        if (refuse)
            throw std::bad_alloc();
        auto p = std::pmr::new_delete_resource()->allocate(n, a);
        live += n;
        peak = std::max(peak, live);
        return p;
    }
    void do_deallocate(void* p, std::size_t n, std::size_t a) override {
        std::pmr::new_delete_resource()->deallocate(p, n, a);
        live -= n;
    }
    bool do_is_equal(const std::pmr::memory_resource& other) const noexcept override {
        return this == &other;
    }
};
PreviewScene scene(PreviewDefinition definition = defaultVolumePreview()) {
    return {std::move(definition),
            {builder, volumeBuilder},
            {100, 1},
            *std::pmr::new_delete_resource()};
}
void ready(SceneJourney& journey) {
    for (unsigned i = 0; i < 10000 && journey.phase() == JourneyPhase::planning; ++i)
        journey.step();
    if (journey.phase() != JourneyPhase::ready)
        std::fprintf(stderr,
                     "Volume plan: %.*s nav=%d source=%d search=%d\n",
                     int(journey.problem().size()),
                     journey.problem().data(),
                     int(journey.report().navigation.issue),
                     int(journey.report().source),
                     int(journey.report().search.status));
    require(journey.phase() == JourneyPhase::ready, "real Volume sequence prepared");
}
void finish(SceneJourney& journey) {
    for (unsigned i = 0;
         i < 10000 && journey.phase() != JourneyPhase::arrived
         && journey.phase() != JourneyPhase::stopped && journey.phase() != JourneyPhase::failed;
         ++i)
        journey.step();
}
void geometry() {
    struct NoGround final : GroundBuilder {
        mutable unsigned calls{};
        GroundBuildResult build(const GroundBuildInput&,
                                const GroundSettings&,
                                GroundBuildLimits,
                                WorkBudget&,
                                std::pmr::memory_resource&) const override {
            ++calls;
            return {GroundBuildStatus::backendFailure, {}, {}};
        }
    } noGround;
    auto d = defaultVolumePreview();
    d.origin = {1e9, -1e9, 1e9};
    Memory memory;
    {
        PreviewScene world(d, {noGround, volumeBuilder}, {100, 4}, memory);
        require(noGround.calls == 0 && !world.ground().mesh && world.volume().volume,
                "Volume never builds a fictitious Ground");
        require(world.revision() == SourceRevision{100, 4}
                    && world.volume().volume->origin() == d.origin,
                "one frame and revision");
        require(world.triangles().size() == 12 * d.obstacles.size()
                    && world.volume().statistics.freeLeaves > 0,
                "closed obstacle geometry and real sparse provider");
        WorkBudget work(10000);
        WorkContext context{work, *std::pmr::new_delete_resource()};
        require(world.volume().volume->locate(d.spawn, context).status == VolumeStatus::ready,
                "provider queries remain LOCAL");
    }
    require(memory.live == 0, "retired scene releases provider storage");
    struct NoVolume final : VolumeBuilder {
        mutable unsigned calls{};
        VolumeBuildResult build(VolumeGeometry&,
                                const VolumeBuildInput&,
                                VolumeSettings,
                                VolumeBuildLimits,
                                WorkBudget&,
                                std::pmr::memory_resource&) const override {
            ++calls;
            return {VolumeStatus::unsupported, {}, {}};
        }
    } noVolume;
    bool rejected = false;
    try {
        PreviewScene refused(d, {noGround, noVolume}, {101, 1}, memory);
    } catch (const std::exception&) {
        rejected = true;
    }
    require(rejected && noVolume.calls == 1 && noGround.calls == 0 && memory.live == 0,
            "substitutable Volume provider refusal propagated without fallback");
    simulation::SceneWorld physical({{1}, {1, 1}, {0, -10, 0}, {.2, .2, .2}, false, 0, 20}, {});
    physical.domain = Aabb::fromCorners({0, 0, 0}, {16, 16, 16});
    const simulation::ForceMotion motion{{.1, 4, 4}, {}, {}, {}, 0};
    simulation::ForceTrajectory actual(motion, 0, 0);
    WorkBudget work(100);
    WorkContext context{work, memory};
    require(physical.validateActual({1}, actual, context).refusal == MovementRefusal::coverage,
            "center inside is insufficient when body exits known world");
    // This independently integrated cubic stays in x=[1,7], y=2, z=1.
    // Its late-time interval enclosure is wider than the actual body sweep.
    // Domain refinement must prove inclusion, while zero depth/credits and
    // an actually escaping body still refuse; no point-only admission.
    physical.domain = Aabb::fromCorners({0, 0, 0}, {8, 8, 8});
    const simulation::ForceMotion still{{4, 4, 4}, {}, {}, {}, 0};
    simulation::ForceTrajectory contained(still, 0, 1);
    memory.refuse = true;
    require(physical.checkDomain(contained, context).status == MovementStatus::ready,
            "successful initial enclosure needs no PMR allocation");
    memory.refuse = false;
    const simulation::ForceMotion cubic{{1, 2, 1}, {}, {2.25, 0, 0}, {-1.125, 0, 0}, 0};
    simulation::ForceTrajectory late(cubic, 3.75, 3.875);
    WorkBudget refined(1000);
    WorkContext checked{refined, memory};
    physical.physics.maximumSubdivision = 0;
    require(physical.validateActual({1}, late, checked).refusal == MovementRefusal::coverage,
            "one broad enclosure cannot certify the late cubic");
    physical.physics.maximumSubdivision = 20;
    require(physical.validateActual({1}, late, checked).status == MovementStatus::ready,
            "bounded interval subdivision proves the whole late sweep inside");
    WorkBudget noWork(0);
    WorkContext exhausted{noWork, memory};
    require(physical.validateActual({1}, late, exhausted).status == MovementStatus::workLimit,
            "domain refinement cannot renew credits");
    const simulation::ForceMotion escapes{{7.9, 2, 1}, {}, {}, {}, 0};
    simulation::ForceTrajectory outside(escapes, 0, 1);
    require(physical.validateActual({1}, outside, checked).refusal == MovementRefusal::coverage,
            "subdivision never admits a body actually outside");
}
void compoundBody() {
    const auto box = [](Vec3 low, Vec3 high) { return *Aabb::fromCorners(low, high); };
    auto d = defaultVolumePreview();
    const auto centered = d.body.parts().front();
    d.body = simulation::BodyBoxes(std::span(&centered, 1), d.maximumGeometryBytes);
    d.origin = {1000, -500, 300};
    d.spawn = {2, 7.5, 3};
    d.goal = {6, 7.5, 3};
    d.obstacles = {box({3.75, 8.125, 2.75}, {4.25, 8.375, 3.25})};
    auto world = scene(d);
    auto config = defaultVolumeJourneySettings();
    config.smoothing.enabled = false;
    SceneJourney journey(
        world, {builder, volumeBuilder}, config, {42}, *std::pmr::new_delete_resource());
    const auto original = journey.view().observation;
    require(journey.plan(false), "plan with the centered volume box");
    ready(journey);
    const auto direct = *journey.report().proposal;
    require(direct.phases == 1, "same-leaf direct route clears obstacle above the body");

    const std::array parts{centered, box({-.125, .75, -.125}, {.125, 1, .125})};
    d.body = simulation::BodyBoxes(parts, d.maximumGeometryBytes);
    require(journey.requestEdit(d, config), "queue Volume shape change");
    journey.frame(0);
    const auto changed = journey.view().observation;
    require(journey.editReport().phase == EditPhase::published && !journey.report().proposal
                && changed.body.value == original.body.value && changed.state == original.state
                && changed.time == original.time
                && changed.source.revision == original.source.revision + 1,
            "new Volume geometry keeps body identity and world position");
    require(journey.plan(false), "replan through the sparse Volume provider");
    ready(journey);
    const auto detour = *journey.report().proposal;
    require(detour.phases > 1 && detour.cost > direct.cost,
            "upper box causes a longer Volume path");
    finish(journey);
    const auto actual = journey.view().observation;
    require(journey.phase() == JourneyPhase::arrived && !actual.owner && !actual.state.support
                && actual.body.value == original.body.value && actual.time > original.time
                && (actual.state.position - (d.goal + d.origin)).length()
                       <= config.execution.positionTolerance,
            "compound Volume body physically arrives in the declared frame");
    std::printf("compound Volume direct_cost=%.9g detour_cost=%.9g phases=%zu\n",
                direct.cost,
                detour.cost,
                detour.phases);
}

void journeys() {
    for (unsigned variant = 0; variant < 4; ++variant) {
        auto d = defaultVolumePreview();
        auto settings = defaultVolumeJourneySettings();
        if (variant == 1) {
            d.origin = {1000, -500, 300};
            std::reverse(d.obstacles.begin(), d.obstacles.end());
        }
        if (variant == 2)
            settings.gravity = {2.25, -9.81, 3.125};
        if (variant == 3)
            d.origin = {1e9, -1e9, 1e9};
        auto world = scene(d);
        Memory memory;
        {
            SceneJourney journey(world, {builder, volumeBuilder}, settings, {1}, memory);
            require(journey.configuration().movements().size() == 1
                        && journey.configuration().movements().front().entry->key() == "rgn.flight",
                    "Volume explicitly selects flight from the shared catalogue");
            const auto* profileTable = journey.configuration().movementChoices().data();
            for (bool reverse : {false, true}) {
                const auto before = journey.view().observation;
                require(journey.plan(reverse), "Volume explicit plan");
                ready(journey);
                require(journey.configuration().movementChoices().data() == profileTable,
                        "Volume forward/return do not rebuild configured models");
                require(journey.view().observation.state == before.state,
                        "planning cannot move actual body");
                require(!journey.view().prediction.empty(), "prepared curve visible");
                for (const auto& p : journey.view().prediction)
                    require(p.model == 3, "host Volume declaration selected");
                std::optional<SourceRevision> grant;
                double maximumY{}, maximumZ{};
                for (unsigned i = 0; i < 10000 && journey.phase() != JourneyPhase::arrived
                                     && journey.phase() != JourneyPhase::failed;
                     ++i) {
                    journey.step();
                    const auto actual = journey.view().observation;
                    const auto p = actual.state.position - d.origin;
                    maximumY = std::max(maximumY, p.y);
                    maximumZ = std::max(maximumZ, p.z);
                    for (const auto& part : d.body.parts()) {
                        const auto body =
                            *Aabb::fromCorners(p + part.minimum(), p + part.maximum());
                        require(d.localBounds.classify(body.minimum()) == PointRelation::inside
                                    && d.localBounds.classify(body.maximum())
                                           == PointRelation::inside,
                                "observed full body stays in known world");
                        for (const auto& solid : d.obstacles)
                            require(!body.overlaps(solid), "observed body never intersects solids");
                    }
                    if (actual.owner) {
                        if (grant)
                            require(actual.owner == grant, "same authority across Volume phases");
                        else
                            grant = actual.owner;
                    } else
                        require(journey.phase() == JourneyPhase::arrived,
                                "no intermediate release");
                }
                const auto actual = journey.view().observation;
                if (journey.phase() != JourneyPhase::arrived)
                    std::fprintf(stderr,
                                 "Volume execution: %.*s issue=%d/%d\n",
                                 int(journey.problem().size()),
                                 journey.problem().data(),
                                 int(journey.executionProblem().issue),
                                 int(journey.executionProblem().movement));
                require(journey.phase() == JourneyPhase::arrived && !actual.owner
                            && !actual.state.support,
                        "free-space observed arrival");
                require((actual.state.position - (reverse ? d.spawn : d.goal) - d.origin).length()
                            <= settings.execution.positionTolerance,
                        "physical endpoint from forces");
                require(maximumY > d.obstacles.front().maximum().y
                            || maximumZ > d.obstacles.front().maximum().z,
                        "actual 3D detour around slab, no destination teleport");
                const auto work = journey.navigationUsed();
                for (unsigned i = 0; i < 8; ++i)
                    journey.step();
                require(journey.view().observation.state == actual.state
                            && journey.view().observation.time > actual.time
                            && journey.navigationUsed() == work,
                        "same physical grant maintains after arrival");
                std::printf(
                    "studio Volume variant=%u reverse=%d nav=%llu host=%llu time=%.9g segments=%zu peak=%zu\n",
                    variant,
                    reverse,
                    static_cast<unsigned long long>(journey.navigationUsed()),
                    static_cast<unsigned long long>(journey.physicalUsed()),
                    journey.view().observation.time,
                    journey.view().prediction.size(),
                    memory.peak);
            }
        }
        require(memory.live == 0, "route and controller allocations released");
    }
}
void interruption() {
    for (double time : {.25, 4.25, 10.25}) {
        auto world = scene();
        const auto settings = defaultVolumeJourneySettings();
        SceneJourney journey(
            world, {builder, volumeBuilder}, settings, {1}, *std::pmr::new_delete_resource());
        require(journey.plan(), "interrupt plan");
        ready(journey);
        for (unsigned i = 0; i < 1000 && journey.view().observation.time < time
                             && journey.phase() != JourneyPhase::failed;
             ++i)
            journey.step();
        const auto moving = journey.view().observation;
        require(moving.owner && moving.state.velocity != Vec3{},
                "interruption starts from actual moving body");
        journey.interrupt();
        finish(journey);
        const auto stopped = journey.view().observation;
        require(journey.phase() == JourneyPhase::stopped && !stopped.owner && !stopped.state.support
                    && stopped.state.velocity == Vec3{},
                "finite unsupported stop");
        require(stopped.time > moving.time
                    && (stopped.state.position - world.definition().goal).length() > 1,
                "not an arrival or instantaneous stop");
        for (unsigned i = 0; i < 8; ++i)
            journey.step();
        require(journey.view().observation.state == stopped.state, "stable after physical stop");
        journey.pause();
        const auto before = journey.view().observation;
        journey.frame(1);
        require(journey.view().observation.time == before.time,
                "pause explicitly freezes development world");
        journey.play();
        journey.frame(.2);
        require(journey.view().observation.time > before.time
                    && journey.view().observation.state == before.state,
                "resume ticks actual gravity compensation");
    }
}
void edits() {
    auto world = scene();
    const auto settings = defaultVolumeJourneySettings();
    SceneJourney journey(
        world, {builder, volumeBuilder}, settings, {1}, *std::pmr::new_delete_resource());
    require(journey.plan(), "edited plan");
    ready(journey);
    journey.step();
    const auto moving = journey.view().observation;
    auto draft = world.definition();
    draft.obstacles.clear();
    require(journey.requestEdit(draft, settings), "edited geometry queued");
    journey.frame(0);
    require(journey.editReport().phase == EditPhase::waitingForStop
                && journey.view().observation.owner == moving.owner,
            "old world retained until physical stop");
    for (unsigned i = 0; i < 1000 && journey.editReport().phase == EditPhase::waitingForStop; ++i)
        journey.step();
    const auto stopped = journey.view().observation;
    require(journey.editReport().phase == EditPhase::published
                && journey.phase() == JourneyPhase::idle && !stopped.owner
                && stopped.time > moving.time,
            "publication after actual unsupported stop");
    require(stopped.source.revision == moving.source.revision + 1
                && stopped.state.velocity == Vec3{} && world.definition().obstacles.empty(),
            "one coherent scene/world revision");
    require(journey.plan(), "explicit replan after edit");
    ready(journey);
    finish(journey);
    require(journey.phase() == JourneyPhase::arrived, "edited Volume arrival");
    const auto before = journey.view().observation;
    draft = world.definition();
    const auto p = before.state.position - draft.origin;
    draft.obstacles.push_back(*Aabb::fromCorners(p - Vec3{1, 1, 1}, p + Vec3{1, 1, 1}));
    require(journey.requestEdit(draft, settings), "collision draft accepted for validation");
    journey.frame(0);
    require(journey.editReport().phase == EditPhase::refused
                && journey.editReport().issue == EditIssue::collision
                && journey.view().observation.state == before.state
                && journey.view().observation.source == before.source,
            "colliding publication refused without reset");
    draft = defaultPreview();
    require(!journey.requestEdit(draft, defaultJourneySettings()),
            "domain switching requires another scene, not a body reset");
    draft = world.definition();
    draft.origin.x += 1;
    require(!journey.requestEdit(draft, settings),
            "unsupported frame rebase cannot move the displayed body");
    draft = world.definition();
    draft.localBounds = *Aabb::fromCorners({0, 0, 0}, {5, 16, 16});
    require(journey.requestEdit(draft, settings), "smaller known domain queued");
    journey.frame(0);
    require(journey.editReport().phase == EditPhase::refused
                && journey.editReport().issue == EditIssue::bodyState
                && journey.view().observation.source == before.source,
            "actual body outside new known domain refuses publication");
}
void resources() {
    auto world = scene();
    for (unsigned cap = 0; cap < 5; ++cap) {
        auto settings = defaultVolumeJourneySettings();
        Memory memory;
        if (cap == 0)
            settings.navigationWork = 0;
        else if (cap == 1)
            settings.maximumPreviewBytes = 0;
        else if (cap == 2)
            settings.sequenceLimits.maximumPhases = 0;
        else if (cap == 3)
            settings.volume->source.maximumProposalsPerState = 0;
        {
            SceneJourney journey(world, {builder, volumeBuilder}, settings, {1}, memory);
            if (cap == 4)
                memory.refuse = true;
            journey.plan();
            finish(journey);
            require(journey.phase() == JourneyPhase::failed && journey.view().observation.time == 0
                        && !journey.view().observation.owner,
                    "resource refusal never becomes success or physical effect");
            require(journey.navigationUsed() <= settings.navigationWork,
                    "no implicit navigation renewal");
        }
        require(memory.live == 0, "refused plan frees owned storage");
    }
    auto definition = defaultVolumePreview();
    definition.volume->limits.maximumRetainedBytes = 0;
    bool refused = false;
    try {
        auto rejected = scene(definition);
    } catch (const std::exception&) {
        refused = true;
    }
    require(refused, "provider cap refused without Ground fallback");
    auto settings = defaultVolumeJourneySettings();
    SceneJourney reference(
        world, {builder, volumeBuilder}, settings, {1}, *std::pmr::new_delete_resource());
    require(reference.plan(), "physical-budget reference");
    ready(reference);
    reference.step();
    const auto firstWork = reference.physicalUsed();
    finish(reference);
    const auto arrivalWork = reference.physicalUsed();
    require(reference.phase() == JourneyPhase::arrived, "reference arrival observed");
    {
        auto scarce = settings;
        scarce.physicalWork = firstWork;
        SceneJourney held(
            world, {builder, volumeBuilder}, scarce, {1}, *std::pmr::new_delete_resource());
        require(held.plan(), "scarce physical plan");
        ready(held);
        held.step();
        const auto owned = held.view().observation;
        require(owned.owner && owned.time > 0, "grant exhausted after actual effects");
        require(held.requestEdit(world.definition(), settings),
                "larger future grant is only a candidate");
        held.frame(0);
        held.step();
        require(held.phase() == JourneyPhase::failed
                    && held.editReport().phase == EditPhase::waitingForStop
                    && held.view().observation.owner == owned.owner
                    && held.view().observation.source == owned.source
                    && held.view().observation.state == owned.state
                    && held.view().observation.time == owned.time
                    && held.physicalUsed() == firstWork,
                "future edit cannot renew an exhausted interruption grant or publish a false stop");
    }
    {
        auto scarce = settings;
        scarce.physicalWork = arrivalWork;
        SceneJourney idle(
            world, {builder, volumeBuilder}, scarce, {1}, *std::pmr::new_delete_resource());
        require(idle.plan(), "holding-budget plan");
        ready(idle);
        finish(idle);
        require(idle.phase() == JourneyPhase::arrived, "arrival within original cap");
        const auto before = idle.view().observation;
        idle.step();
        require(idle.phase() == JourneyPhase::failed && !idle.view().observation.owner
                    && idle.view().observation.state == before.state
                    && idle.view().observation.time == before.time
                    && idle.physicalUsed() == arrivalWork,
                "holding tick refuses explicitly without renewing its exhausted physical grant");
    }
}
void externalScenario(ExternalNeighborScene mode) {
    Memory memory;
    const SceneBuilders builders{builder, volumeBuilder};
    const auto definition = defaultExternalPreview(mode);
    PreviewScene scene(definition, builders, {1, 1}, memory);
    auto settings = defaultExternalJourneySettings();
    settings.rerouteAfterExternalRefusal = mode == ExternalNeighborScene::signalLoss;
    SceneJourney journey(scene, builders, settings, {1}, memory, defaultExternalNeighbor(mode));
    auto app = defaultSettings();
    app.domain = SceneDomain::volume;
    app.neighbor = mode;
    app.scenario = Scenario::forward;
    app.maximumFrames = 512;
    ScenarioDriver driver(app, scene, journey);
    const auto initial = journey.view();
    require(initial.companion && !initial.companion->owner && initial.companionParts.size() == 1,
            "the external body has its own observed geometry and no owner");
    require(!driver.finished(), "a scripted fixture requires a terminal outcome");
    for (std::uint64_t i = 0;
         i < app.maximumFrames && !driver.finished() && journey.phase() != JourneyPhase::failed;
         ++i)
        driver.advance(settings.physicalStep);
    if (!driver.finished())
        driver.summary();
    require(driver.finished(), "guarded Volume fixture reaches its exact expected outcome");
    const auto end = journey.view();
    require(end.companion.has_value(), "the last real neighbor sample is inspectable");
    if (mode == ExternalNeighborScene::passage)
        require((end.observation.state.position - definition.goal).length() < 1e-6
                    && end.companion->time == end.observation.time
                    && end.companion->state.position != initial.companion->state.position,
                "the independent neighbor actually moves while the provider route is executed");
    if (mode == ExternalNeighborScene::signalLoss)
        require(end.companion->time == initial.companion->time
                    && end.companion->state == initial.companion->state
                    && end.observation.time > end.companion->time
                    && !journey.report().external->detourPrepared,
                "the inspector does not synthesize a new sample after signal loss");
    if (mode == ExternalNeighborScene::conflict)
        require(end.observation.version == initial.observation.version
                    && end.observation.state == initial.observation.state,
                "the refused first movement leaves the initial observation intact");
}

void externalDetour(bool available) {
    Memory memory;
    const SceneBuilders builders{builder, volumeBuilder};
    auto definition = defaultExternalPreview(ExternalNeighborScene::detour);
    auto settings = defaultExternalJourneySettings();
    settings.rerouteAfterExternalRefusal = true;
    auto neighbor = defaultExternalNeighbor(ExternalNeighborScene::detour);
    if (!available) {
        // The direct segment remains within range, while the free leaf's
        // center is farther away and supplies no alternative departure.
        definition.goal = {6, 4, 4};
        neighbor.initial = {4, 4, 4};
        settings.volume->generationDistance = 5;
    }
    PreviewScene world(definition, builders, {1, 1}, memory);
    SceneJourney journey(world, builders, settings, {1}, memory, neighbor);
    require(journey.plan(), "plan the original Volume route");
    ready(journey);
    const auto original = journey.report().proposal;
    const auto before = journey.view().observation;
    const auto navigation = journey.navigationUsed();
    journey.step();
    const auto unchanged = journey.view().observation;
    if (journey.phase() != JourneyPhase::planning)
        std::fprintf(
            stderr,
            "detour departure phases=%zu phase=%d issue=%d movement=%d refusal=%d clock=%g nav=%llu host=%llu\n",
            original ? original->phases : 0,
            static_cast<int>(journey.phase()),
            static_cast<int>(journey.report().execution.issue),
            static_cast<int>(journey.report().execution.movement),
            static_cast<int>(journey.report().execution.refusal),
            unchanged.time,
            static_cast<unsigned long long>(journey.navigationUsed()),
            static_cast<unsigned long long>(journey.physicalUsed()));
    require(
        journey.phase() == JourneyPhase::planning && !unchanged.owner
            && unchanged.version == before.version && unchanged.time == before.time
            && unchanged.state == before.state && journey.navigationUsed() >= navigation
            && journey.physicalUsed() > 0,
        "a settled departure refusal starts a new search without applying motion or refunding work");
    const auto refusedWork = journey.physicalUsed();
    if (!available) {
        finish(journey);
        const auto refused = journey.view().observation;
        require(
            journey.phase() == JourneyPhase::failed
                && journey.report().search.status == SearchStatus::noPath
                && refused.state == before.state && refused.time == before.time
                && refused.version == before.version && !refused.owner
                && journey.physicalUsed() == refusedWork,
            "the exhausted alternative search leaves the original no-effect observation intact");
        return;
    }
    ready(journey);
    const auto replacement = journey.report().proposal;
    require(original && replacement && replacement->revision != original->revision
                && journey.report().external->detourPrepared
                && replacement->phases > original->phases && journey.physicalUsed() == refusedWork,
            "find an alternate guide from the unchanged physical departure");
    finish(journey);
    const auto arrival = journey.view().observation;
    if (journey.phase() != JourneyPhase::arrived)
        std::fprintf(
            stderr,
            "external detour failed phase=%d issue=%d movement=%d refusal=%d time=%.17g position=%.17g,%.17g,%.17g\n",
            static_cast<int>(journey.phase()),
            static_cast<int>(journey.report().execution.issue),
            static_cast<int>(journey.report().execution.movement),
            static_cast<int>(journey.report().execution.refusal),
            arrival.time,
            arrival.state.position.x,
            arrival.state.position.y,
            arrival.state.position.z);
    require(journey.phase() == JourneyPhase::arrived && !arrival.owner
                && (arrival.state.position - definition.goal).length() < 1e-6,
            "physically reach the original destination with the alternate route");
    std::printf("external detour nav=%llu host=%llu peak=%zu arrival=%.17g\n",
                static_cast<unsigned long long>(journey.navigationUsed()),
                static_cast<unsigned long long>(journey.physicalUsed()),
                memory.peak,
                arrival.time);
    Memory directMemory;
    PreviewScene directWorld(definition, builders, {1, 1}, directMemory);
    neighbor.initial.z = 10; // Keep the same moving body clear of the direct segment.
    SceneJourney direct(directWorld, builders, settings, {1}, directMemory, neighbor);
    require(direct.plan(), "plan the comparison route under the same grants");
    finish(direct);
    const auto directArrival = direct.view().observation;
    require(direct.phase() == JourneyPhase::arrived && !direct.report().external->detourPrepared
                && directArrival.time < arrival.time
                && (directArrival.state.position - definition.goal).length() < 1e-6,
            "the unobstructed comparison reaches the same destination directly");
    std::printf("external direct nav=%llu host=%llu peak=%zu arrival=%.17g\n",
                static_cast<unsigned long long>(direct.navigationUsed()),
                static_cast<unsigned long long>(direct.physicalUsed()),
                directMemory.peak,
                directArrival.time);
}

struct ExternalStopScenario {
    bool cancel{}, displaced{};
    std::optional<std::uint64_t> navigationWork;
    std::optional<double> observationsUntil;
};
struct ExternalStopReference {
    std::uint64_t navigationWork;
    double frontierTime;
};

ExternalStopReference externalTransitionDetour(ExternalStopScenario scenario) {
    Memory memory;
    const SceneBuilders builders{builder, volumeBuilder};
    const auto definition = defaultExternalPreview(ExternalNeighborScene::transitionDetour);
    PreviewScene world(definition, builders, {1, 1}, memory);
    auto settings = defaultExternalJourneySettings();
    settings.rerouteAfterExternalRefusal = true;
    auto neighbor = defaultExternalNeighbor(ExternalNeighborScene::transitionDetour);
    settings.navigationWork = scenario.navigationWork.value_or(settings.navigationWork);
    neighbor.observationsUntil = scenario.observationsUntil;
    SceneJourney journey(world, builders, settings, {1}, memory, neighbor);
    require(journey.plan(), "plan the original Volume course");
    ready(journey);
    const auto original = journey.report().proposal;
    require(original && original->phases > 1, "the original course has an applied prefix");
    for (unsigned tick = 0;
         tick < 32
         && (journey.phase() == JourneyPhase::ready || journey.phase() == JourneyPhase::executing);
         ++tick)
        journey.step();
    const auto refused = journey.report();
    const auto frontier = journey.view().observation;
    require(refused.phase == JourneyPhase::stopping && refused.command
                && refused.command->kind == MovementCommandKind::transition && refused.external
                && refused.external->receipt
                && refused.external->receipt->status == ExecutionReceiptStatus::declined
                && frontier.owner == refused.command->execution && frontier.time > 0
                && frontier.state.velocity == Vec3{} && frontier.state.position != definition.spawn,
            "a transition refusal preserves the actually applied prefix and its owner");
    journey.step();
    const auto pending = journey.report();
    const auto held = journey.view().observation;
    require(pending.phase == JourneyPhase::stopping && pending.command
                && pending.command->kind == MovementCommandKind::interrupt && pending.external
                && pending.external->receipt
                && pending.external->receipt->status == ExecutionReceiptStatus::unknown
                && held.owner == frontier.owner && held.version == frontier.version
                && held.time == frontier.time && held.state == frontier.state && pending.proposal
                && pending.proposal->revision == original->revision,
            "an unresolved stop leaves the old owner and prevents a replacement plan");
    if (scenario.cancel)
        journey.interrupt();
    if (scenario.displaced)
        require(journey.disturb({0, 0, -.625}),
                "an impulse changes the body during the pending stop");
    journey.step();
    const auto stopped = journey.view().observation;
    const ExternalStopReference reference{pending.navigationWork, frontier.time};
    if (scenario.observationsUntil) {
        const auto lost = journey.report();
        require(lost.phase == JourneyPhase::failed && lost.external && !lost.external->sampled
                    && lost.external->boundsValid && !lost.external->detourPrepared
                    && lost.execution.movement == MovementStatus::stale
                    && stopped.owner == frontier.owner && lost.external->receipt
                    && lost.external->receipt->status == ExecutionReceiptStatus::unknown
                    && lost.navigationWork == pending.navigationWork,
                "observation loss preserves the old authority and prevents a replacement plan");
        return reference;
    }
    const bool expectedStop =
        scenario.displaced
            ? stopped.time > frontier.time && stopped.state.position != frontier.state.position
                  && stopped.state.velocity == Vec3{}
            : stopped.time == frontier.time && stopped.state == frontier.state;
    require(!stopped.owner && stopped.version > frontier.version && expectedStop
                && journey.physicalUsed() > pending.physicalWork
                && journey.navigationUsed() >= pending.navigationWork,
            "settlement releases authority at the observed frontier without resetting grants");
    if (scenario.cancel) {
        require(journey.phase() == JourneyPhase::stopped
                    && !journey.report().external->detourPrepared,
                "explicit interruption while the receipt is unknown cancels the detour");
        return reference;
    }
    if (scenario.navigationWork) {
        const auto limited = journey.report();
        require(limited.phase == JourneyPhase::stopped && limited.external
                    && !limited.external->detourPrepared
                    && limited.execution.movement == MovementStatus::workLimit
                    && limited.navigationWork == *scenario.navigationWork && limited.proposal
                    && limited.proposal->revision == original->revision,
                "exhausted recovery grant leaves the observed stop in place");
        return reference;
    }
    require(journey.phase() == JourneyPhase::planning,
            "only the applied stop starts the replacement search");
    ready(journey);
    const auto replacement = journey.report();
    require(replacement.external && replacement.external->detourPrepared && replacement.proposal
                && replacement.proposal->revision != original->revision,
            "the replacement uses a different execution episode");
    finish(journey);
    const auto arrival = journey.view().observation;
    require(journey.phase() == JourneyPhase::arrived && !arrival.owner
                && (arrival.state.position - definition.goal).length() < 1e-6
                && arrival.time > stopped.time,
            "the alternate course reaches the original goal after the confirmed stop");
    std::printf("external transition %snav=%llu host=%llu peak=%zu stop=%.17g arrival=%.17g\n",
                scenario.displaced ? "shifted " : "",
                static_cast<unsigned long long>(journey.navigationUsed()),
                static_cast<unsigned long long>(journey.physicalUsed()),
                memory.peak,
                stopped.time,
                arrival.time);
    if (scenario.displaced)
        return reference;
    Memory directMemory;
    PreviewScene directWorld(definition, builders, {1, 1}, directMemory);
    neighbor.initial.z = 10;
    SceneJourney direct(directWorld, builders, settings, {1}, directMemory, neighbor);
    require(direct.plan(), "plan the same course with a clear crossing");
    finish(direct);
    const auto directArrival = direct.view().observation;
    require(direct.phase() == JourneyPhase::arrived && !direct.report().external->detourPrepared
                && directArrival.time < arrival.time && directArrival.state == arrival.state,
            "compare the observed detour to the same course with a clear crossing");
    std::printf("external clear transition nav=%llu host=%llu peak=%zu arrival=%.17g\n",
                static_cast<unsigned long long>(direct.navigationUsed()),
                static_cast<unsigned long long>(direct.physicalUsed()),
                directMemory.peak,
                directArrival.time);
    return reference;
}

void profile(unsigned count) {
    require(count > 0, "positive profile count");
    std::uint64_t navigation{}, physics{}, ticks{};
    std::size_t peak{};
    for (unsigned trial = 0; trial < count; ++trial) {
        Memory memory;
        {
            PreviewScene world(defaultVolumePreview(), {builder, volumeBuilder}, {100, 1}, memory);
            SceneJourney journey(
                world, {builder, volumeBuilder}, defaultVolumeJourneySettings(), {1}, memory);
            require(journey.plan(), "profile plan");
            ready(journey);
            for (unsigned i = 0; i < 10000 && journey.phase() != JourneyPhase::arrived
                                 && journey.phase() != JourneyPhase::failed;
                 ++i) {
                const auto before = journey.view().observation.time;
                journey.step();
                ticks += journey.view().observation.time > before;
            }
            require(journey.phase() == JourneyPhase::arrived, "profile actual arrival");
            const auto arrived = journey.view().observation;
            for (unsigned i = 0; i < 8; ++i) {
                const auto before = journey.view().observation.time;
                journey.step();
                const auto actual = journey.view().observation;
                require(journey.phase() == JourneyPhase::arrived && actual.time > before
                            && actual.state == arrived.state,
                        "profile counts only successful real holding ticks");
                ++ticks;
            }
            navigation += journey.navigationUsed();
            physics += journey.physicalUsed();
            peak = std::max(peak, memory.peak);
        }
        require(memory.live == 0, "profile releases every trial");
    }
    std::printf(
        "studio Volume profile trials=%u navigation=%llu physics=%llu physical_ticks=%llu peak_pmr=%zu\n",
        count,
        static_cast<unsigned long long>(navigation),
        static_cast<unsigned long long>(physics),
        static_cast<unsigned long long>(ticks),
        peak);
}
}
int main(int argc, char** argv) {
    try {
        require(argc >= 2, "Volume category");
        const std::string_view category = argv[1];
        if (category == "profile") {
            require(argc == 3, "profile count");
            const std::string_view value = argv[2];
            unsigned count{};
            const auto p = std::from_chars(value.data(), value.data() + value.size(), count);
            require(p.ec == std::errc{} && p.ptr == value.data() + value.size(),
                    "profile count syntax");
            profile(count);
            return 0;
        }
        require(argc == 2, "one Volume category");
        if (category == "geometry")
            geometry();
        else if (category == "journeys")
            journeys();
        else if (category == "interruption")
            interruption();
        else if (category == "edits")
            edits();
        else if (category == "resources")
            resources();
        else if (category == "compound-body")
            compoundBody();
        else if (category == "external-passage")
            externalScenario(ExternalNeighborScene::passage);
        else if (category == "external-conflict")
            externalScenario(ExternalNeighborScene::conflict);
        else if (category == "external-loss")
            externalScenario(ExternalNeighborScene::signalLoss);
        else if (category == "external-detour")
            externalDetour(true);
        else if (category == "external-no-detour")
            externalDetour(false);
        else if (category == "external-transition-detour")
            externalTransitionDetour({});
        else if (category == "external-detour-cancel")
            externalTransitionDetour({.cancel = true});
        else if (category == "external-shifted-stop") {
            externalTransitionDetour({.displaced = true});
            externalTransitionDetour({.cancel = true, .displaced = true});
        } else if (category == "external-shifted-stop-limits") {
            const auto reference = externalTransitionDetour({.displaced = true});
            externalTransitionDetour(
                {.displaced = true, .navigationWork = reference.navigationWork});
            externalTransitionDetour(
                {.displaced = true, .observationsUntil = reference.frontierTime});
        } else
            throw std::runtime_error("Unknown Volume category");
        std::printf("studio Volume %s: passed\n", argv[1]);
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "studio Volume: %s\n", error.what());
        return 1;
    }
}
