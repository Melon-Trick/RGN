// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "navigation/journey.h"
#include "presentation/camera.h"
#include "simulation/movement_descriptions.h"
#include <algorithm>
#include <charconv>
#include <chrono>
#include <numbers>
#include <cstdio>
#include <set>
#include <stdexcept>
#include <string_view>
#include <vector>

namespace {
using namespace rgn;
using namespace rgn::studio;
const RecastGroundBuilder builder;
const SparseVolumeBuilder volumeBuilder;
void require(bool value, const char* text) {
    if (!value)
        throw std::runtime_error(text);
}
struct CountedMemory final : std::pmr::memory_resource {
    std::size_t live{};
    bool refuse{};
    void* do_allocate(std::size_t bytes, std::size_t alignment) override {
        if (refuse)
            throw std::bad_alloc();
        auto p = std::pmr::new_delete_resource()->allocate(bytes, alignment);
        live += bytes;
        return p;
    }
    void do_deallocate(void* p, std::size_t bytes, std::size_t alignment) override {
        std::pmr::new_delete_resource()->deallocate(p, bytes, alignment);
        live -= bytes;
    }
    bool do_is_equal(const std::pmr::memory_resource& other) const noexcept override {
        return this == &other;
    }
};
PreviewScene scene(PreviewDefinition d = defaultPreview()) {
    RecastGroundBuilder builder;
    return {std::move(d), {builder, volumeBuilder}, {1, 1}, *std::pmr::new_delete_resource()};
}
void ready(SceneJourney& journey, const char* stage = "journey") {
    for (unsigned i = 0; i < 10000 && journey.phase() == JourneyPhase::planning; ++i)
        journey.step();
    if (journey.phase() != JourneyPhase::ready && journey.phase() != JourneyPhase::arrived) {
        const auto r = journey.report();
        std::fprintf(stderr,
                     "%s not ready: %.*s source=%d search=%d navigation=%d movement=%d\n",
                     stage,
                     int(r.problem.size()),
                     r.problem.data(),
                     int(r.source),
                     int(r.search.status),
                     int(r.navigation.issue),
                     int(r.navigation.movement));
    }
    require(journey.phase() == JourneyPhase::ready || journey.phase() == JourneyPhase::arrived,
            "complete route ready");
}
template <class Step>
void finish(SceneJourney& journey, Step step) {
    for (unsigned i = 0; i < 10000; ++i) {
        const auto phase = journey.phase();
        if (phase == JourneyPhase::arrived || phase == JourneyPhase::stopped
            || phase == JourneyPhase::failed)
            return;
        step();
    }
    throw std::runtime_error("development journey test iteration limit");
}
void finish(SceneJourney& journey) {
    finish(journey, [&] { journey.step(); });
}
void partialRoute(SceneDomain domain, bool refusals = false, bool airborne = false) {
    const auto volume = domain == SceneDomain::volume;
    const auto mixed = domain == SceneDomain::mixed;
    auto definition = volume  ? defaultVolumePreview()
                      : mixed ? defaultMixedPreview()
                              : defaultPreview();
    auto settings = volume  ? defaultVolumeJourneySettings()
                    : mixed ? defaultMixedJourneySettings()
                            : defaultJourneySettings();
    const auto box = [](Vec3 low, Vec3 high) { return *Aabb::fromCorners(low, high); };
    if (volume) {
        definition.origin = {64, 16, 32};
        definition.obstacles.clear();
        definition.volume->bounds = box({0, 0, 0}, {8, 8, 8});
    } else if (mixed) {
        definition.obstacles = {box({7, -.25, -4}, {9, 8.5, 4})};
    } else {
        definition.obstacles = {box({4.1, -.5, -4}, {4.9, 6, 4})};
    }
    settings.following.enabled = false;
    settings.smoothing.enabled = true;
    const bool flightHold = volume || airborne;
    const auto& hold = flightHold ? simulation::demonstration::keys::flight
                                  : simulation::demonstration::keys::walk;
    const auto duration = flightHold ? settings.volume->duration : settings.durations.front();
    settings.partialRoute = JourneyPartialSettings{volume ? NavigationPartialMode::missingData
                                                          : NavigationPartialMode::disconnected,
                                                   std::string(hold),
                                                   duration,
                                                   .25};
    const auto cause = volume ? SearchStatus::missingData : SearchStatus::noPath;
    const auto goal = definition.origin + definition.goal;
    auto geometry = scene(definition);
    auto& memory = *std::pmr::new_delete_resource();
    SceneJourney journey(geometry, {builder, volumeBuilder}, settings, {1}, memory);
    const auto initial = journey.view().observation;
    require(!journey.request(JourneyAction::resumePartial)
                && journey.request(JourneyAction::planForward),
            "planning is the only initial action for a partial route");
    journey.frame(0);
    ready(journey, "initial partial journey");
    const auto proposed = journey.report();
    require(proposed.partialRoute && proposed.partialRoute->route.cause == cause
                && proposed.partialRoute->route.originalGoal.position == goal
                && !proposed.partialRoute->observed && !proposed.partialRoute->resumable
                && !proposed.smoothing && !journey.request(JourneyAction::resumePartial),
            "the partial guide keeps the original goal and awaits the physical hold");
    finish(journey);
    const auto stopped = journey.view().observation;
    const auto observed = journey.report().partialRoute;
    require(journey.phase() == JourneyPhase::stopped && observed && observed->observed
                && observed->resumable && !stopped.owner && stopped.time > initial.time
                && stopped.state.support.has_value() != flightHold
                && (stopped.state.position - observed->route.stop.position).length()
                       <= settings.execution.positionTolerance,
            "the actual stop has a released owner and can resume");

    if (volume) {
        definition.volume->bounds.reset();
        definition.goal = {12, 4, 4};
        settings.volume->duration += settings.physicalStep;
    } else if (mixed) {
        definition.obstacles = defaultMixedPreview().obstacles;
    } else {
        definition.platforms = defaultPreview().platforms;
        definition.obstacles = defaultPreview().obstacles;
    }
    if (refusals) {
        auto invalid = settings;
        invalid.partialRoute->hold = "unselected";
        require(journey.requestEdit(definition, invalid), "queue an unselected hold model");
        journey.frame(0);
        require(journey.editReport().phase == EditPhase::refused
                    && geometry.revision() == stopped.source
                    && journey.report().partialRoute->resumable,
                "invalid model keeps the previous revision and observed proof");
    }
    settings.partialRoute.reset();
    settings.smoothing.enabled = false;
    const auto publish = [&](const JourneySettings& options) {
        const auto previous = geometry.revision();
        require(journey.requestEdit(definition, options)
                    && !journey.request(JourneyAction::resumePartial),
                "publishing coverage occupies the UI command slot");
        journey.frame(0);
        const auto current = journey.view().observation;
        require(journey.editReport().phase == EditPhase::published && current.source != previous
                    && current.state == stopped.state && current.time == stopped.time
                    && !current.owner && journey.report().partialRoute->resumable
                    && journey.phase() == JourneyPhase::idle,
                "publication preserves the observed stop and waits for a resume command");
    };
    if (domain == SceneDomain::ground) {
        const auto platforms = definition.platforms;
        definition.platforms.erase(definition.platforms.begin() + 1);
        publish(settings);
        require(journey.request(JourneyAction::resumePartial),
                "request with a replaced goal support");
        journey.frame(0);
        require(journey.phase() == JourneyPhase::failed
                    && journey.report().navigation.issue == NavigationIssue::stale
                    && journey.report().partialRoute->resumable,
                "the original goal cannot silently acquire another support ID");
        definition.platforms = platforms;
    }
    if (refusals) {
        auto empty = settings;
        empty.navigationWork = 0;
        publish(empty);
        require(journey.request(JourneyAction::resumePartial), "request a new grant of zero");
        journey.frame(0);
        require(journey.phase() == JourneyPhase::failed && journey.navigationUsed() == 0
                    && journey.report().navigation.issue == NavigationIssue::workLimit
                    && journey.report().partialRoute->resumable
                    && journey.view().observation.state == stopped.state,
                "a denied grant preserves the proof and physical position");
    }
    publish(settings);
    require(journey.request(JourneyAction::resumePartial)
                && !journey.request(JourneyAction::planForward)
                && !journey.view().observation.owner,
            "resume is a queued intent and owns the planner slot for its frame");
    journey.frame(0);
    ready(journey, "resumed partial journey");
    require(!journey.report().partialRoute && !journey.view().observation.owner,
            "the new proposal is complete and has yet to command the body");
    finish(journey);
    const auto arrived = journey.view().observation;
    require(journey.phase() == JourneyPhase::arrived && !arrived.owner
                && arrived.time > stopped.time
                && (arrived.state.position - goal).length() <= settings.execution.positionTolerance
                && !journey.request(JourneyAction::resumePartial),
            "the confirmed continuation reaches the original destination");
}
void profilePartialFrames(std::string_view mode, std::string_view repetitions) {
    unsigned count{};
    const auto parsed =
        std::from_chars(repetitions.data(), repetitions.data() + repetitions.size(), count);
    const bool partial = mode == "missing-data";
    require((partial || mode == "disabled") && parsed.ec == std::errc{}
                && parsed.ptr == repetitions.data() + repetitions.size() && count > 0
                && count <= 64,
            "bounded partial frame profile");
    using Clock = std::chrono::steady_clock;
    auto definition = defaultVolumePreview();
    definition.obstacles.clear();
    definition.volume->bounds = Aabb::fromCorners({0, 0, 0}, {8, 8, 8});
    constexpr Vec3 endpoint{4, 4, 4};
    if (!partial)
        definition.goal = endpoint;
    auto settings = defaultVolumeJourneySettings();
    settings.smoothing.enabled = false;
    settings.following.enabled = false;
    if (partial)
        settings.partialRoute =
            JourneyPartialSettings{NavigationPartialMode::missingData,
                                   std::string(simulation::demonstration::keys::flight),
                                   settings.volume->duration,
                                   .25};
    auto geometry = scene(definition);
    auto& memory = *std::pmr::new_delete_resource();
    std::vector<double> times;
    for (unsigned run = 0; run <= count; ++run) {
        SceneJourney journey(geometry, {builder, volumeBuilder}, settings, {1}, memory);
        require(journey.request(JourneyAction::planForward), "queue the frame profile route");
        journey.frame(0);
        ready(journey, "frame profile preparation");
        const auto planned = journey.report().partialRoute;
        require(bool(planned) == partial && (!planned || planned->route.stop.position == endpoint),
                "frame profile uses the same travel endpoint");
        journey.play();
        for (unsigned frames = 0; frames < 10'000; ++frames) {
            const bool travel = journey.view().observation.time < settings.volume->duration;
            const auto start = Clock::now();
            journey.frame(settings.physicalStep);
            const auto report = journey.report();
            const auto end = Clock::now();
            if (run && travel)
                times.push_back(std::chrono::duration<double, std::micro>(end - start).count());
            if (report.phase == JourneyPhase::stopped || report.phase == JourneyPhase::arrived
                || report.phase == JourneyPhase::failed)
                break;
        }
        const auto observed = journey.view().observation;
        require(journey.phase() == (partial ? JourneyPhase::stopped : JourneyPhase::arrived)
                    && !observed.owner
                    && (observed.state.position - endpoint).length()
                           <= settings.execution.positionTolerance,
                "frame profile validates the terminal observation");
    }
    require(!times.empty(), "sampled travel frames");
    std::ranges::sort(times);
    const auto p95 = (95 * times.size() + 99) / 100 - 1;
    std::printf(
        "partial Studio frames mode=%.*s repetitions=%u travel_frames=%zu median_us=%.2f p95_us=%.2f\n",
        int(mode.size()),
        mode.data(),
        count,
        times.size(),
        times[times.size() / 2],
        times[p95]);
}
void rankedDestinations(SceneDomain domain) {
    const bool mixed = domain == SceneDomain::mixed;
    const bool volume = domain == SceneDomain::volume;
    auto definition = mixed    ? defaultMixedPreview()
                      : volume ? defaultVolumePreview()
                               : defaultPreview();
    definition.origin = {1000, 0, -1000};
    auto settings = mixed    ? defaultMixedJourneySettings()
                    : volume ? defaultVolumeJourneySettings()
                             : defaultJourneySettings();
    auto geometry = scene(definition);
    SceneJourney journey(
        geometry, {builder, volumeBuilder}, settings, {1}, *std::pmr::new_delete_resource());
    const auto before = journey.view().observation;
    const auto source = volume ? NavigationSourceDomain::volume : NavigationSourceDomain::ground;
    JourneyDestinations inputs{{
        {definition.goal, source},
        {definition.spawn, source, true, 1.25},
        {volume ? definition.localBounds.maximum() + Vec3{1, 0, 0} : definition.goal,
         source,
         volume},
    }};
    if (mixed)
        inputs.back() = {settings.mixed->ports.back().airborne, NavigationSourceDomain::volume};
    require(journey.supportsDestinationRanking() && journey.requestDestinations(inputs)
                && !journey.request(JourneyAction::planForward),
            "a ranking command exclusively occupies the next frame");
    journey.frame(0);
    const auto ranking = journey.destinationRanking();
    if (ranking && !ranking->selectable)
        std::fprintf(stderr,
                     "rank issue=%d navigation credits=%llu\n",
                     int(ranking->problem.issue),
                     static_cast<unsigned long long>(journey.report().navigationWork));
    require(ranking && ranking->selectable && ranking->entries.size() == inputs.size()
                && ranking->problem.issue == NavigationIssue::none,
            "native ranking publishes the complete candidate list");
    const auto goal = std::ranges::find_if(
        ranking->entries, [](const auto& entry) { return entry.candidate.id == 1; });
    const auto spawn = std::ranges::find_if(
        ranking->entries, [](const auto& entry) { return entry.candidate.id == 2; });
    require(goal != ranking->entries.end() && spawn != ranking->entries.end() && goal->costs
                && goal->costs->route > 0 && goal->costs->route == goal->costs->total
                && spawn->costs && spawn->costs->route == 0 && spawn->costs->total == 1.25
                && ranking->entries.front().costs->total <= ranking->entries[1].costs->total,
            "rank reflects native path cost and independent terminal adjustment");
    const auto third = std::ranges::find_if(
        ranking->entries, [](const auto& entry) { return entry.candidate.id == 3; });
    require(third != ranking->entries.end(), "the third application ID is preserved");
    if (mixed)
        require(third->eligibility == DestinationEligibility::reachable && third->costs
                    && third->costs->route > 0,
                "mixed ranking compares an airborne target with the ground targets");
    else
        require(
            third->eligibility
                    == (volume ? DestinationEligibility::absent : DestinationEligibility::excluded)
                && !journey.requestDestination(3),
            "unavailable rows cannot be selected");
    const auto classified = journey.view().observation;
    require(classified.state == before.state && classified.time == before.time
                && classified.source == before.source && !classified.owner
                && !journey.report().playing,
            "ranking neither acts nor advances physics");
    const auto rankWork = journey.report().navigationWork;
    require(journey.requestDestination(1) && !journey.requestDestination(2),
            "an explicit candidate choice is queued once");
    journey.frame(0);
    ready(journey);
    const auto prepared = journey.view().observation;
    require(journey.report().navigationWork > rankWork && prepared.state == before.state
                && prepared.time == before.time && !prepared.owner
                && !journey.destinationRanking()->selectable
                && journey.destinationRanking()->entries.size() == inputs.size(),
            "selection keeps the ranking visible and prepares under its original work grant");
    require(journey.request(JourneyAction::play), "play of selected destination is explicit");
    journey.frame(0);
    finish(journey);
    const auto arrived = journey.view().observation;
    const auto error = (arrived.state.position - definition.origin - definition.goal).length();
    if (journey.phase() != JourneyPhase::arrived || error > settings.execution.positionTolerance)
        std::fprintf(stderr, "arrival phase=%d, position error=%g\n", int(journey.phase()), error);
    require(journey.phase() == JourneyPhase::arrived && arrived.time > before.time
                && error <= settings.execution.positionTolerance && !arrived.owner,
            "the host actually reaches the selected destination");
}
void rankedDestinationResources() {
    const auto definition = defaultPreview();
    const auto source = NavigationSourceDomain::ground;
    const JourneyDestinations inputs{{
        {definition.goal, source},
        {definition.spawn, source},
        {definition.goal, source, false},
    }};
    auto geometry = scene(definition);
    auto config = defaultJourneySettings();
    auto limited = config;
    limited.navigationWork = 0;
    SceneJourney starved(
        geometry, {builder, volumeBuilder}, limited, {1}, *std::pmr::new_delete_resource());
    require(starved.requestDestinations(inputs), "limited ranking request queues");
    starved.frame(0);
    const auto refused = starved.destinationRanking();
    require(refused && refused->problem.issue == NavigationIssue::workLimit
                && refused->entries.empty() && !starved.requestDestination(1)
                && !starved.view().observation.owner,
            "missing credit publishes a refusal without a selectable route");

    SceneJourney journey(
        geometry, {builder, volumeBuilder}, config, {1}, *std::pmr::new_delete_resource());
    auto invalid = inputs;
    invalid.front().terminalCost = -1;
    require(journey.requestDestinations(invalid),
            "invalid terminal cost reaches native validation");
    journey.frame(0);
    require(journey.destinationRanking()->problem.issue == NavigationIssue::invalidInput
                && !journey.requestDestination(1),
            "native validation refuses negative terminal cost");
    require(journey.requestDestinations(inputs), "a valid ranking follows an explicit new request");
    journey.frame(0);
    require(journey.destinationRanking()->selectable && journey.request(JourneyAction::interrupt),
            "a completed ranking can be cancelled");
    journey.frame(0);
    require(!journey.requestDestination(1), "cancelled ranking cannot open a plan");
    require(journey.requestDestinations(inputs), "ranking can be replaced on request");
    journey.frame(0);
    require(journey.destinationRanking()->selectable && journey.requestEdit(definition, config)
                && !journey.requestDestination(1),
            "geometry editing takes precedence over old candidates");
    journey.frame(0);
    require(journey.editReport().phase == EditPhase::published && !journey.destinationRanking(),
            "publication retires the prior scene ranking");
}
void journeys() {
    for (bool reordered : {false, true}) {
        auto d = defaultPreview();
        d.origin = {1000, 0, -1000};
        if (reordered)
            std::reverse(d.platforms.begin(), d.platforms.end());
        auto geometry = scene(d);
        auto config = defaultJourneySettings();
        SceneJourney journey(
            geometry, {builder, volumeBuilder}, config, {1}, *std::pmr::new_delete_resource());
        require(journey.view().observation.state.position == d.spawn + d.origin,
                "exact initial host position");
        const auto* profileTable = journey.configuration().movementChoices().data();
        for (bool reverse : {false, true}) {
            const auto before = journey.view().observation;
            require(journey.plan(reverse), "explicit plan accepted");
            ready(journey);
            require(journey.configuration().movementChoices().data() == profileTable,
                    "forward/return reuse the resolved profile table");
            require(journey.view().observation.state == before.state,
                    "planning/preview does not snap or move body");
            std::set<std::size_t> kinds;
            for (const auto& s : journey.view().prediction)
                kinds.insert(s.model);
            require(kinds == std::set<std::size_t>{0, 1, 2},
                    "shared search selected walk jump dash");
            std::optional<SourceRevision> grant;
            std::size_t phases{};
            for (unsigned tick = 0; tick < 10000 && journey.phase() != JourneyPhase::arrived
                                    && journey.phase() != JourneyPhase::failed;
                 ++tick) {
                journey.step();
                const auto observed = journey.view().observation;
                phases = std::max(phases, journey.actionIndex());
                if (observed.owner) {
                    if (grant)
                        require(observed.owner == grant,
                                "one authority across ALL selected phases");
                    else
                        grant = observed.owner;
                } else
                    require(journey.phase() == JourneyPhase::arrived,
                            "no release/reacquire gap at an intermediate endpoint");
            }
            require(grant && phases > 1, "multi-phase execution really observed");
            const auto actual = journey.view().observation;
            if (journey.phase() != JourneyPhase::arrived)
                std::fprintf(stderr,
                             "execution failed: %.*s cause=%d movement=%d\n",
                             int(journey.problem().size()),
                             journey.problem().data(),
                             int(journey.executionProblem().issue),
                             int(journey.executionProblem().movement));
            require(journey.phase() == JourneyPhase::arrived && !actual.owner,
                    "arrival observed and control released");
            require((actual.state.position - ((reverse ? d.spawn : d.goal) + d.origin)).length()
                        <= config.execution.positionTolerance,
                    "exact configured destination");
            require(actual.time > before.time && journey.physicalUsed() > 0,
                    "real physical time/work");
            std::printf(
                "studio journey reordered=%d reverse=%d time=%.9g nav=%llu host=%llu segments=%zu\n",
                reordered,
                reverse,
                actual.time,
                static_cast<unsigned long long>(journey.navigationUsed()),
                static_cast<unsigned long long>(journey.physicalUsed()),
                journey.view().prediction.size());
        }
    }
}
void compoundBody() {
    const auto box = [](Vec3 low, Vec3 high) { return *Aabb::fromCorners(low, high); };
    auto d = defaultPreview();
    d.origin = {1000, 0, -1000};
    d.platforms = {box({0, -1, -3}, {8, -.5, 3})};
    // Offset from the sampled lattice so the routing case has a margin;
    // exact contacts and unresolved sub-ULP margins have force-level tests.
    d.obstacles = {box({1.875, .75, -.36}, {2.125, 1.125, .36})};
    d.spawn = {1, 0, 0};
    d.goal = {3, 0, 0};
    auto world = scene(d);
    auto config = defaultJourneySettings();
    config.smoothing.enabled = false;
    SceneJourney journey(
        world, {builder, volumeBuilder}, config, {41}, *std::pmr::new_delete_resource());
    const auto original = journey.view().observation;
    require(journey.plan(false), "plan with legacy centered body");
    ready(journey);
    const auto direct = *journey.report().proposal;
    require(direct.phases == 1
                && direct.cost == config.walk.objective.costPerSecond * config.durations[0],
            "one walking phase clears the overhead obstacle");

    const std::array parts{d.body.parts().front(), box({-.125, .625, -.125}, {.125, 1, .125})};
    d.body = simulation::BodyBoxes(parts, d.maximumGeometryBytes);
    auto exhausted = config;
    exhausted.physicalWork = 0;
    require(journey.requestEdit(d, exhausted), "explicit edit with zero publication credits");
    journey.frame(0);
    require(journey.editReport().phase == EditPhase::refused
                && journey.editReport().issue == EditIssue::workLimit
                && journey.view().observation.source == original.source
                && journey.report().proposal->revision == direct.revision,
            "failed admission preserves old shape and route");
    auto blocked = d;
    blocked.obstacles.push_back(box({.875, .75, -.25}, {1.125, 1.125, .25}));
    require(journey.requestEdit(blocked, config), "queue a collision on the added hitbox at rest");
    journey.frame(0);
    require(journey.editReport().phase == EditPhase::refused
                && journey.editReport().issue == EditIssue::collision
                && journey.view().observation.source == original.source
                && world.definition().body.parts().size() == 1,
            "the added hitbox blocks publication at the current pose");
    require(journey.requestEdit(d, config), "queue same-plane compound body");
    journey.frame(0);
    const auto changed = journey.view().observation;
    require(journey.editReport().phase == EditPhase::published
                && world.definition().body.parts().size() == 2 && !journey.report().proposal
                && changed.body.value == original.body.value && changed.state == original.state
                && changed.time == original.time
                && changed.source.revision == original.source.revision + 1,
            "publication changes shape under the same body and reference pose");
    require(journey.plan(false), "replan with compound body");
    ready(journey);
    const auto detour = *journey.report().proposal;
    require(detour.cost > direct.cost && journey.report().search.cost > direct.cost,
            "Ground search chooses a different physically admissible route");
    finish(journey);
    const auto actual = journey.view().observation;
    require(journey.phase() == JourneyPhase::arrived && !actual.owner && actual.state.support
                && actual.body.value == original.body.value && actual.time > original.time
                && (actual.state.position - (d.goal + d.origin)).length()
                       <= config.execution.positionTolerance,
            "compound Ground body physically reaches the destination");
    std::printf("compound Ground direct_cost=%.9g detour_cost=%.9g phases=%zu\n",
                direct.cost,
                detour.cost,
                detour.phases);
}

void linkInspection() {
    auto geometry = scene();
    SceneJourney journey(geometry,
                         {builder, volumeBuilder},
                         defaultJourneySettings(),
                         {1},
                         *std::pmr::new_delete_resource());
    const auto before = journey.view().observation;
    require(journey.requestLinkInspection() && !journey.requestLinkInspection(),
            "inspection queues one departure query");
    journey.frame(0);
    ready(journey);
    const auto* detail = journey.report().inspection;
    require(detail && !detail->truncated() && !detail->path().empty() && !detail->phases().empty()
                && detail->effects().empty() && !detail->pending(),
            "a prepared route has no applied effects");
    bool accepted = false, refused = false;
    for (const auto& option : detail->options()) {
        if (option.from != detail->path().front().state)
            continue;
        accepted |= option.score.has_value();
        refused |= !option.score && option.refusal != MovementRefusal::none;
    }
    require(accepted && refused,
            "Studio exposes admitted and refused departure links from the same plan");
    for (std::size_t edge = 1; edge < detail->path().size(); ++edge) {
        const auto& chosen = detail->path()[edge];
        require(std::ranges::any_of(detail->options(),
                                    [&](const auto& option) {
                                        return option.from == detail->path()[edge - 1].state
                                               && option.target == chosen.state
                                               && option.action == chosen.action && option.score
                                               && !option.model.empty();
                                    }),
                "each selected arc matches a scored physical offer at its own source");
    }
    const auto after = journey.view().observation;
    require(after.state == before.state && after.version == before.version && !after.owner,
            "the inspection does not move or claim the agent");
    require(journey.plan() && !journey.report().inspection,
            "a new normal plan clears the inspection");
}

void inspectRuns() {
    for (auto domain : {SceneDomain::ground, SceneDomain::volume, SceneDomain::mixed}) {
        auto geometry = scene(domain == SceneDomain::ground   ? defaultPreview()
                              : domain == SceneDomain::volume ? defaultVolumePreview()
                                                              : defaultMixedPreview());
        auto settings = domain == SceneDomain::ground   ? defaultJourneySettings()
                        : domain == SceneDomain::volume ? defaultVolumeJourneySettings()
                                                        : defaultMixedJourneySettings();
        SceneJourney normal(
            geometry, {builder, volumeBuilder}, settings, {1}, *std::pmr::new_delete_resource());
        require(normal.plan(), "ordinary control plan");
        ready(normal);
        finish(normal);
        require(normal.phase() == JourneyPhase::arrived && !normal.report().inspection,
                "ordinary route without trace");
        std::optional<SegmentReplay> reference;
        for (int attempt = 0; attempt < 3; ++attempt) {
            if (attempt == 2)
                settings.maximumInspectionBytes = 1;
            SceneJourney journey(geometry,
                                 {builder, volumeBuilder},
                                 settings,
                                 {1},
                                 *std::pmr::new_delete_resource());
            require(journey.requestLinkInspection(), "inspect a fresh run");
            journey.frame(0);
            ready(journey);
            finish(journey);
            const auto* detail = journey.report().inspection;
            require(detail && journey.phase() == normal.phase()
                        && journey.navigationUsed() == normal.navigationUsed()
                        && journey.physicalUsed() == normal.physicalUsed()
                        && journey.view().observation.state == normal.view().observation.state
                        && journey.report().search.cost == normal.report().search.cost
                        && detail->peakBytes() <= settings.maximumInspectionBytes,
                    "inspection is passive under both full and exhausted trace budgets");
            if (attempt == 2) {
                require(detail->truncated() && detail->effects().empty(),
                        "missing evidence stays absent");
                continue;
            }
            const auto effects = detail->effects();
            if (!attempt)
                std::printf(
                    "inspection domain=%d offers=%zu nodes=%zu phases=%zu effects=%zu peak=%zu truncated=%d\n",
                    int(domain),
                    detail->options().size(),
                    detail->path().size(),
                    detail->phases().size(),
                    effects.size(),
                    detail->peakBytes(),
                    detail->truncated());
            require(!detail->truncated() && !effects.empty() && !detail->pending()
                        && effects.back().observed == journey.view().observation.state
                        && effects.back().version == journey.view().observation.version,
                    "confirmed effects reach the final observation");
            if (domain == SceneDomain::volume) {
                require(detail->phases().size() + 1 != detail->path().size()
                            && std::ranges::none_of(
                                detail->phases(),
                                [](const auto& phase) { return phase.graphEdge.has_value(); }),
                        "shortcut phases never impersonate original graph edges");
            }
            for (const auto& effect : effects)
                require(effect.phase < detail->phases().size()
                            && effect.status == ExecutionReceiptStatus::applied,
                        "effect points to an admitted guide phase");
            if (!reference) {
                reference.emplace(effects, settings.maximumInspectionBytes);
                continue;
            }
            using Cause = SegmentDifference::Cause;
            require(!reference->compare(effects, true)
                        && !reference->compare(effects.first(1), false),
                    "two independent runs match and a prefix is not a failure");
            const auto shorter = reference->compare(effects.first(1), true);
            require(shorter && shorter->index == 1 && shorter->cause == Cause::length,
                    "a finished short replay is missing a receipt");
            std::vector<InspectedEffect> altered(effects.begin(), effects.end());
            altered.back().observed.velocity.x += 1;
            auto difference = reference->compare(altered, true);
            require(difference && difference->index == effects.size() - 1
                        && difference->cause == Cause::observation,
                    "changed observation");
            altered[1].status = ExecutionReceiptStatus::declined;
            difference = reference->compare(altered, true);
            require(difference && difference->index == 1 && difference->cause == Cause::receipt,
                    "first differing receipt");
            ++altered.front().sequence;
            difference = reference->compare(altered, true);
            require(difference && difference->index == 0 && difference->cause == Cause::command,
                    "earlier command takes precedence");
        }
    }
}

void corridorGeometry() {
    const auto box = [](Vec3 low, Vec3 high) { return *Aabb::fromCorners(low, high); };
    const auto sweep = box({0, 0, 0}, {1, 1, 1});
    const auto domain = box({-2, -3, -3}, {4, 4, 4});
    std::array solids{box({4, 3, 3}, {5, 4, 4}), box({1.5, 2, 0}, {3, 3, 2})};
    const auto measure = [&](std::optional<Aabb> boundaries, WorkBudget& budget) {
        return simulation::clearance_detail::sceneClearance(sweep, boundaries, solids, budget);
    };
    WorkBudget enough(2);
    const auto first = measure(domain, enough);
    require(first.status == SearchSourceStatus::ready && first.distance <= 1 && first.distance > .99
                && enough.used() == solids.size(),
            "whole-sweep lower bound is the largest separated axis of the closest box");
    std::swap(solids.front(), solids.back());
    WorkBudget reverse(2);
    require(measure(domain, reverse).distance == first.distance,
            "changing solid order preserves the score");
    WorkBudget limited(1);
    require(measure(domain, limited).status == SearchSourceStatus::workLimit,
            "incomplete occupied-space scan refuses the score");
    WorkBudget none(0);
    const auto contact = measure(box({-2, -2, -2}, {1, 3, 3}), none);
    require(contact.status == SearchSourceStatus::ready && contact.distance == 0
                && none.used() == 0,
            "touching a domain face concludes conservatively without scanning solids");
}

struct CorridorEvidence {
    std::uint64_t navigation, physical;
    std::size_t searchPeak;
    bool heldCanonical{};
};

using FrameSamples = std::vector<std::chrono::steady_clock::duration>;
struct CorridorFrames {
    FrameSamples planning, execution;
    FrameSamples firstCommand[2], firstMotion[2];
};

void timedFrame(SceneJourney& journey, double elapsed, FrameSamples& samples) {
    const auto start = std::chrono::steady_clock::now();
    journey.frame(elapsed);
    const auto time = std::chrono::steady_clock::now() - start;
    samples.push_back(time);
}

CorridorEvidence corridorJourney(bool fly,
                                 std::optional<MovementRoutePreference> preference,
                                 CorridorFrames* frames = nullptr,
                                 bool inspect = false) {
    auto geometry = scene(fly ? defaultVolumePreview() : defaultPreview());
    auto settings = fly ? defaultVolumeJourneySettings() : defaultJourneySettings();
    settings.routePreference = preference;
    SceneJourney journey(
        geometry, {builder, volumeBuilder}, settings, {1}, *std::pmr::new_delete_resource());
    using Clock = std::chrono::steady_clock;
    const auto started = frames ? Clock::now() : Clock::time_point{};
    if (frames) {
        require(inspect ? journey.requestLinkInspection()
                        : journey.request(JourneyAction::planForward),
                "Studio queues the planning action");
        timedFrame(journey, 0, frames->planning);
        for (unsigned i = 0; i < 10000 && journey.phase() == JourneyPhase::planning; ++i)
            timedFrame(journey, 0, frames->planning);
        require(journey.phase() == JourneyPhase::ready, "Studio frames prepare the scored guide");
    } else {
        require(journey.plan(), "corridor preference opens the regular native planner");
        ready(journey);
    }
    const auto planned = journey.report();
    require(!inspect
                || (planned.inspection && !planned.inspection->truncated()
                    && !planned.inspection->options().empty()),
            "inspection records the search");
    const auto& effective = journey.configuration().values().routePreference;
    require(planned.search.status == SearchStatus::found && planned.proposal
                && std::isfinite(planned.search.cost) && journey.physicalUsed() == 0
                && effective.has_value() == preference.has_value(),
            "native objective flows from Studio settings to a prepared physical route");
    if (preference)
        require(std::get<MovementRoutePreference>(*effective).mode == preference->mode,
                "the search uses the published preference");
    const auto heldCanonical = journey.awaitingCanonicalAdmission();
    if (heldCanonical)
        require(planned.smoothing && !planned.smoothing->committed
                    && planned.smoothing->problem.movement == MovementStatus::refused
                    && planned.proposal->revision == planned.smoothing->report.input
                    && !journey.view().observation.owner,
                "a refused reshape keeps the original scored guide without executing");
    if (frames) {
        require(journey.request(JourneyAction::play), "Studio queues explicit admission");
        const auto step = settings.physicalStep / settings.playbackRate;
        const auto origin = journey.view().observation.state.position;
        bool command{}, motion{};
        finish(journey, [&] {
            timedFrame(journey, step, frames->execution);
            if (!motion) {
                const auto elapsed = Clock::now() - started;
                if (!command && journey.report().command) {
                    frames->firstCommand[fly].push_back(elapsed);
                    command = true;
                }
                if (journey.view().observation.state.position != origin) {
                    frames->firstMotion[fly].push_back(elapsed);
                    motion = true;
                }
            }
        });
        require(command && motion, "host observes both a proposal and a displaced body");
        require(!inspect || !journey.report().inspection->truncated(),
                "complete trace under configured quota");
    } else
        finish(journey);
    require(journey.phase() == JourneyPhase::arrived && !journey.view().observation.owner,
            "the ordinary actuator reaches the destination and releases its authority");
    return {journey.navigationUsed(),
            journey.physicalUsed(),
            planned.search.statistics.peakBytes,
            heldCanonical};
}

void corridorJourneys() {
    const auto fastest =
        corridorJourney(false, MovementRoutePreference{MovementRouteMode::fastest});
    const auto margin =
        corridorJourney(false, MovementRoutePreference{MovementRouteMode::clearance, .25});
    const auto balanced =
        corridorJourney(true, MovementRoutePreference{MovementRouteMode::balanced, .25, 1});
    require(fastest.heldCanonical || margin.heldCanonical || balanced.heldCanonical,
            "one selected route exercises an explicit acceptance of the fallback guide");
}

void printFrameSamples(const char* stage, FrameSamples& samples) {
    require(!samples.empty(), "Studio frame profile has samples");
    std::sort(samples.begin(), samples.end());
    const auto middle = samples.size() / 2;
    const auto p95 = samples.size() - samples.size() / 20 - 1;
    const auto ms = [](auto value) {
        return std::chrono::duration<double, std::milli>(value).count();
    };
    std::printf("%s frames=%zu median_ms=%.6f p95_ms=%.6f maximum_ms=%.6f\n",
                stage,
                samples.size(),
                (ms(samples[middle]) + ms(samples[(samples.size() - 1) / 2])) / 2,
                ms(samples[p95]),
                ms(samples.back()));
}

void profileCorridor(std::string_view mode, std::string_view repetitions, bool timeFrames) {
    const bool inspect = mode == "inspect";
    require(mode == "model" || mode == "clearance" || (timeFrames && inspect),
            "corridor profile mode");
    unsigned count{};
    const auto parsed =
        std::from_chars(repetitions.data(), repetitions.data() + repetitions.size(), count);
    require(parsed.ec == std::errc{} && parsed.ptr == repetitions.data() + repetitions.size()
                && count && (!timeFrames || count <= 32),
            "positive profile repetitions, at most 32 pairs for frame samples");
    const auto preference =
        mode == "clearance"
            ? std::optional{MovementRoutePreference{MovementRouteMode::clearance, .25}}
            : std::nullopt;
    CorridorEvidence total{};
    CorridorFrames frames;
    for (unsigned index = 0; index < count; ++index)
        for (bool fly : {false, true}) {
            const auto result =
                corridorJourney(fly, preference, timeFrames ? &frames : nullptr, inspect);
            total.navigation += result.navigation;
            total.physical += result.physical;
            total.searchPeak = std::max(total.searchPeak, result.searchPeak);
        }
    std::printf("corridor profile pairs=%u credits=%llu physics=%llu maximum_search_bytes=%zu\n",
                count,
                static_cast<unsigned long long>(total.navigation),
                static_cast<unsigned long long>(total.physical),
                total.searchPeak);
    if (timeFrames) {
        printFrameSamples("planning", frames.planning);
        printFrameSamples("execution", frames.execution);
        printFrameSamples("ground_command", frames.firstCommand[0]);
        printFrameSamples("ground_motion", frames.firstMotion[0]);
        printFrameSamples("volume_command", frames.firstCommand[1]);
        printFrameSamples("volume_motion", frames.firstMotion[1]);
    }
}

void corridorEdit() {
    auto geometry = scene();
    auto settings = defaultJourneySettings();
    SceneJourney journey(
        geometry, {builder, volumeBuilder}, settings, {1}, *std::pmr::new_delete_resource());
    const auto revision = geometry.revision();
    settings.routePreference = MovementRoutePreference{MovementRouteMode::balanced, .25, 0};
    require(!journey.requestEdit(geometry.definition(), settings)
                && journey.editReport().issue == EditIssue::settings
                && geometry.revision() == revision && !journey.settings().routePreference,
            "invalid preferred-margin weights leave the current scene intact");
    settings.routePreference->clearanceWeight = 2;
    require(journey.requestEdit(geometry.definition(), settings), "corridor edit queued");
    journey.frame(0);
    require(journey.editReport().phase == EditPhase::published && geometry.revision() != revision
                && journey.settings().routePreference->clearanceWeight == 2
                && journey.physicalUsed() == 0 && journey.navigationUsed() == 0,
            "configured mode publishes with the new scene before explicit planning");
}

void controls() {
    auto geometry = scene();
    SceneJourney journey(geometry,
                         {builder, volumeBuilder},
                         defaultJourneySettings(),
                         {1},
                         *std::pmr::new_delete_resource());
    JourneyControl& commands = journey;
    require(commands.request(JourneyAction::planForward) && !commands.request(JourneyAction::play),
            "single bounded intent slot");
    const auto original = commands.view().observation;
    journey.frame(0);
    ready(journey);
    require(commands.view().observation.state == original.state,
            "intent plan preserves physical state");
    require(commands.request(JourneyAction::step), "step intent");
    journey.frame(0);
    const auto stepped = commands.view().observation;
    require(stepped.time > original.time && stepped.owner, "one physical step owns movement");
    require(!journey.plan(true) && commands.view().observation.state == stepped.state,
            "no replan/reset of owned moving body");
    journey.pause();
    const auto work = journey.navigationUsed();
    journey.frame(10);
    require(commands.view().observation.time == stepped.time && journey.navigationUsed() == work,
            "pause freezes development world and retains owner");
    require(commands.request(JourneyAction::interrupt), "interrupt intent");
    journey.frame(0);
    require(journey.phase() == JourneyPhase::stopping && commands.view().observation.owner,
            "interrupt does not release immediately");
    finish(journey);
    require(journey.phase() == JourneyPhase::stopped && !commands.view().observation.owner,
            "finite physical interruption");
    require(commands.view().observation.state.velocity == Vec3{}, "actual stopped velocity");
    {
        SceneJourney unstarted(geometry,
                               {builder, volumeBuilder},
                               defaultJourneySettings(),
                               {1},
                               *std::pmr::new_delete_resource());
        require(unstarted.plan(), "prepared cancellation plan");
        ready(unstarted);
        const auto before = unstarted.view().observation;
        unstarted.interrupt();
        finish(unstarted);
        require(unstarted.phase() == JourneyPhase::stopped
                    && unstarted.view().observation.state == before.state
                    && unstarted.view().observation.time == before.time
                    && !unstarted.view().observation.owner,
                "unstarted sequence cancellation has no physical effects");
    }
    {
        auto definition = defaultPreview();
        definition.goal = definition.spawn;
        auto same = scene(definition);
        SceneJourney empty(same,
                           {builder, volumeBuilder},
                           defaultJourneySettings(),
                           {1},
                           *std::pmr::new_delete_resource());
        require(empty.plan(), "equal endpoint plan");
        ready(empty);
        const auto before = empty.view().observation;
        require(empty.view().prediction.empty(), "empty result has no invented segment");
        empty.step();
        require(
            empty.phase() == JourneyPhase::arrived && empty.view().observation.state == before.state
                && empty.view().observation.time == before.time && !empty.view().observation.owner,
            "empty sequence confirms actual observation without actuation");
    }
}
void simulationClock() {
    auto geometry = scene();
    auto settings = defaultJourneySettings();
    settings.maximumStepsPerFrame = 2;
    SceneJourney journey(
        geometry, {builder, volumeBuilder}, settings, {1}, *std::pmr::new_delete_resource());
    require(journey.plan(), "clock plan");
    ready(journey);
    journey.play();
    journey.frame(1);
    const auto first = journey.view().observation;
    require(first.time > 0 && first.time <= 2 * settings.physicalStep
                && journey.backlogSeconds() > .8,
            "frame work bounded without dropping backlog");
    journey.pause();
    journey.frame(20);
    require(journey.view().observation.time == first.time, "paused elapsed not integrated");
    journey.interrupt();
    finish(journey);
    require(!journey.view().observation.owner, "clock test safely stopped");
    settings.physicalStep = .07;
    settings.execution.maximumStep = .07;
    SceneJourney fractional(
        geometry, {builder, volumeBuilder}, settings, {1}, *std::pmr::new_delete_resource());
    require(fractional.plan(), "fractional clock plan");
    ready(fractional);
    fractional.play();
    for (unsigned i = 0; i < 10000 && fractional.phase() != JourneyPhase::arrived
                         && fractional.phase() != JourneyPhase::failed;
         ++i) {
        fractional.frame(.023);
        require(fractional.backlogSeconds() >= 0 && std::isfinite(fractional.backlogSeconds()),
                "short final intervals retain nonnegative backlog");
    }
    require(fractional.phase() == JourneyPhase::arrived && !fractional.view().observation.owner,
            "nondividing physical/render steps complete observed route");
}
void profiles() {
    auto geometry = scene();
    auto settings = defaultJourneySettings();
    settings.dash.limits.maximumRange = 4;
    CountedMemory sourceOnlyMemory, terminatedMemory;
    auto disabledSearch = settings;
    disabledSearch.searchLimits = {0, 0, 0};
    SceneJourney sourceOnly(
        geometry, {builder, volumeBuilder}, disabledSearch, {1}, sourceOnlyMemory);
    const auto sourceProfileBytes = sourceOnlyMemory.live;
    sourceOnly.plan();
    finish(sourceOnly);
    require(sourceOnly.phase() == JourneyPhase::failed, "disabled search retains only source");
    SceneJourney restricted(geometry, {builder, volumeBuilder}, settings, {1}, terminatedMemory);
    const auto restrictedProfileBytes = terminatedMemory.live;
    require(restricted.plan(), "restricted source builds");
    finish(restricted);
    require(restricted.phase() == JourneyPhase::failed
                && restricted.report().search.status == SearchStatus::noPath,
            "finite profile cannot bridge wide gap");
    require(restricted.view().observation.time == 0 && !restricted.view().observation.owner,
            "no path has no effects");
    require(sourceProfileBytes > 0 && restrictedProfileBytes > 0
                && terminatedMemory.live == restrictedProfileBytes
                && sourceOnlyMemory.live == sourceProfileBytes,
            "planner retires source/search while the resolved profile remains owned and accounted");
    require(restricted.configuration().movements().size() == 3
                && restricted.configuration().movementProvenance()->selection
                       == ConfigurationOrigin::profile,
            "Ground selects only its three host declarations");
    settings = defaultJourneySettings();
    settings.strategy = "studio.unknown";
    SceneJourney unknown(
        geometry, {builder, volumeBuilder}, settings, {1}, *std::pmr::new_delete_resource());
    require(!unknown.plan() && unknown.report().navigation.issue == NavigationIssue::strategy
                && unknown.report().navigation.strategy == SearchCreationStatus::unknownStrategy
                && unknown.view().observation.time == 0,
            "selected absent strategy refused without fallback");
    settings = defaultJourneySettings();
    settings.physicalStep = 0;
    bool refused = false;
    try {
        SceneJourney invalid(
            geometry, {builder, volumeBuilder}, settings, {1}, *std::pmr::new_delete_resource());
    } catch (const std::invalid_argument&) {
        refused = true;
    }
    require(refused, "invalid step configuration refused");
    settings = defaultJourneySettings();
    settings.maximumStrategyKeyLength = 0;
    refused = false;
    try {
        SceneJourney invalid(
            geometry, {builder, volumeBuilder}, settings, {1}, *std::pmr::new_delete_resource());
    } catch (const std::invalid_argument&) {
        refused = true;
    }
    require(refused, "configuration key length is an explicit admitted limit");
}
void resources() {
    auto geometry = scene();
    auto settings = defaultJourneySettings();
    settings.navigationWork = 0;
    for (unsigned cap = 0; cap < 4; ++cap) {
        auto invalid = defaultJourneySettings();
        CountedMemory memory;
        if (cap == 0)
            invalid.profile.work = 0;
        else if (cap == 1)
            invalid.profile.catalogue.maximumBytes = 0;
        else if (cap == 2)
            invalid.profile.resolution.maximumBytes = 0;
        else
            invalid.profile.resolution.maximumEntries = 0;
        bool refused = false;
        try {
            SceneJourney unavailable(geometry, {builder, volumeBuilder}, invalid, {1}, memory);
        } catch (const std::invalid_argument&) {
            refused = true;
        }
        require(
            refused && memory.live == 0,
            "profile admission respects its own work/collection/byte caps without a partial scene");
    }
    {
        CountedMemory memory;
        memory.refuse = true;
        bool refused = false;
        try {
            SceneJourney unavailable(
                geometry, {builder, volumeBuilder}, defaultJourneySettings(), {1}, memory);
        } catch (const std::bad_alloc&) {
            refused = true;
        }
        require(refused && memory.live == 0,
                "profile constructor propagates upstream allocation refusal");
    }
    SceneJourney empty(
        geometry, {builder, volumeBuilder}, settings, {1}, *std::pmr::new_delete_resource());
    require(!empty.plan() && empty.navigationUsed() == 0 && !empty.view().observation.owner,
            "no automatic grant growth");
    settings = defaultJourneySettings();
    settings.sourceLimits.maximumStates = 1;
    SceneJourney anchorLimit(
        geometry, {builder, volumeBuilder}, settings, {1}, *std::pmr::new_delete_resource());
    require(!anchorLimit.plan() && anchorLimit.report().source == SearchSourceStatus::stateLimit,
            "exact anchors quota refuses whole source");
    settings = defaultJourneySettings();
    settings.maximumPreviewBytes = 0;
    SceneJourney display(
        geometry, {builder, volumeBuilder}, settings, {1}, *std::pmr::new_delete_resource());
    require(display.plan(), "display cap plan");
    finish(display);
    require(display.phase() == JourneyPhase::failed && display.view().observation.time == 0,
            "prediction cap has no physical effects");
    settings = defaultJourneySettings();
    SceneJourney baseline(
        geometry, {builder, volumeBuilder}, settings, {1}, *std::pmr::new_delete_resource());
    require(baseline.plan(), "baseline plan");
    ready(baseline);
    settings.navigationWork = baseline.navigationUsed() + 500;
    SceneJourney bounded(
        geometry, {builder, volumeBuilder}, settings, {1}, *std::pmr::new_delete_resource());
    require(bounded.plan(), "bounded plan");
    ready(bounded);
    finish(bounded);
    require(bounded.phase() == JourneyPhase::stopped && !bounded.view().observation.owner
                && bounded.view().observation.time > 0,
            "exhausted navigation still completes physical stop");
    require(bounded.executionProblem().movement == MovementStatus::workLimit
                && bounded.navigationUsed() <= settings.navigationWork,
            "stop retains budget cause and does not refund");
    for (unsigned limit = 0; limit < 4; ++limit) {
        auto caps = defaultJourneySettings();
        if (limit == 0)
            caps.maximumPathBytes = 0;
        else if (limit == 1)
            caps.sequenceLimits.maximumPhases = 0;
        else if (limit == 2)
            caps.sequenceLimits.maximumScratchBytes = 0;
        else
            caps.sequenceLimits.maximumRetainedBytes = 0;
        CountedMemory memory;
        SceneJourney limited(geometry, {builder, volumeBuilder}, caps, {1}, memory);
        const auto retainedProfile = memory.live;
        require(limited.plan(), "bounded composition source admitted");
        finish(limited);
        require(
            limited.phase() == JourneyPhase::failed
                && limited.report().navigation.issue != NavigationIssue::none
                && limited.view().observation.time == 0 && !limited.view().observation.owner
                && memory.live == retainedProfile,
            "whole path/sequence refusal has no effects or retained planner allocations beyond its profile");
    }
}
void editAdmission() {
    auto geometry = scene();
    auto settings = defaultJourneySettings();
    SceneJourney journey(
        geometry, {builder, volumeBuilder}, settings, {1}, *std::pmr::new_delete_resource());
    require(journey.plan(), "admission baseline plan");
    ready(journey);
    const auto original = journey.view().observation;
    const auto mesh = geometry.ground().mesh.get();
    const auto work = journey.navigationUsed();
    const auto refuses =
        [&](PreviewDefinition definition, JourneySettings config, EditIssue issue) {
            require(journey.requestEdit(definition, config), "edit intent accepted for validation");
            journey.frame(0);
            require(journey.editReport().phase == EditPhase::refused
                        && journey.editReport().issue == issue,
                    "typed edit refusal");
            const auto actual = journey.view().observation;
            require(geometry.ground().mesh.get() == mesh && actual.state == original.state
                        && actual.time == original.time && actual.source == original.source
                        && actual.version == original.version,
                    "invalid edit preserves published scene and physical observation");
            require(journey.phase() == JourneyPhase::ready && journey.navigationUsed() == work,
                    "refused idle edit preserves prepared route and grant");
        };
    auto bad = geometry.definition();
    bad.platforms.clear();
    refuses(bad, settings, EditIssue::buildOrDefinition);
    bad = geometry.definition();
    bad.body = simulation::BodyBoxes(Vec3{.25, 1, .25});
    refuses(bad, settings, EditIssue::bodyShape);
    bad = geometry.definition();
    bad.obstacles.push_back(*Aabb::fromCorners({.9, -.5, -.1}, {1.1, .5, .1}));
    refuses(bad, settings, EditIssue::collision);
    bad = geometry.definition();
    bad.platforms[1] = *Aabb::fromCorners({5, -1, -2}, {8, -.25, 2});
    refuses(bad, settings, EditIssue::bodyState);
    auto invalid = settings;
    invalid.physicalStep = 0;
    refuses(geometry.definition(), invalid, EditIssue::settings);
    invalid = settings;
    invalid.physics.mass = 0;
    refuses(geometry.definition(), invalid, EditIssue::settings);
    invalid = settings;
    invalid.dash.limits.maximumRange = std::numeric_limits<double>::quiet_NaN();
    refuses(geometry.definition(), invalid, EditIssue::settings);
    finish(journey);
    require(journey.phase() == JourneyPhase::arrived,
            "old valid route remains executable after refusals");
}
void editPublication() {
    auto geometry = scene();
    auto settings = defaultJourneySettings();
    SceneJourney journey(
        geometry, {builder, volumeBuilder}, settings, {1}, *std::pmr::new_delete_resource());
    require(journey.plan(), "publication baseline plan");
    ready(journey);
    const auto before = journey.view().observation;
    const auto work = journey.navigationUsed();
    auto changed = geometry.definition();
    changed.goal.x = 15.5;
    std::reverse(changed.platforms.begin(), changed.platforms.end());
    require(journey.requestEdit(changed, settings) && !journey.request(JourneyAction::planForward),
            "edit occupies the one intent slot");
    require(!journey.requestEdit(changed, settings) && !journey.plan(),
            "no overwrite or competing attempt while edit queued");
    require(journey.view().observation.source == before.source, "request itself cannot publish");
    journey.frame(0);
    const auto after = journey.view().observation;
    require(journey.editReport().phase == EditPhase::published
                && journey.phase() == JourneyPhase::idle,
            "published edit requires explicit plan");
    require(after.source == SourceRevision{before.source.identity, before.source.revision + 1}
                && after.version == before.version + 1,
            "one coherent new world/observation revision");
    require(after.state.position == before.state.position
                && after.state.velocity == before.state.velocity && after.time == before.time
                && !after.owner,
            "no body or clock reset");
    require(after.state.support == MovementSupport{3} && before.state.support == MovementSupport{1},
            "support remapped under revision at the same physical point");
    require(journey.view().prediction.empty() && journey.navigationUsed() == work,
            "old route retired without a hidden grant or replan");
    journey.frame(1);
    require(journey.phase() == JourneyPhase::idle && journey.view().observation.time == before.time,
            "published scene stays idle");
    require(journey.plan(), "explicit edited plan");
    ready(journey);
    finish(journey);
    require(journey.phase() == JourneyPhase::arrived
                && (journey.view().observation.state.position - changed.goal).length()
                       <= settings.execution.positionTolerance,
            "edited destination physically reached");
    const auto arrived = journey.view().observation;
    auto unsupported = geometry.definition();
    unsupported.goal = unsupported.spawn;
    unsupported.platforms.erase(unsupported.platforms.begin());
    require(journey.requestEdit(unsupported, settings), "request removal of current support");
    journey.frame(0);
    require(journey.editReport().phase == EditPhase::refused
                && journey.editReport().issue == EditIssue::bodyState,
            "removing current support cannot snap body to spawn");
    require(journey.view().observation.state == arrived.state
                && journey.view().observation.source == arrived.source
                && journey.view().observation.time == arrived.time,
            "unsupported publication leaves arrived body intact");
}
void editCycle() {
    for (bool rejectAtLanding : {false, true}) {
        auto geometry = scene();
        auto settings = defaultJourneySettings();
        SceneJourney journey(
            geometry, {builder, volumeBuilder}, settings, {1}, *std::pmr::new_delete_resource());
        require(journey.plan(), "airborne edit plan");
        ready(journey);
        for (unsigned i = 0; i < 1000 && journey.view().observation.state.support; ++i)
            journey.step();
        const auto airborne = journey.view().observation;
        require(airborne.owner && !airborne.state.support && airborne.state.position.y > 0,
                "real airborne editing state");
        auto invalid = settings;
        invalid.physicalStep = 0;
        require(journey.requestEdit(geometry.definition(), invalid),
                "invalid airborne draft queued");
        journey.frame(0);
        require(journey.editReport().phase == EditPhase::refused
                    && journey.phase() == JourneyPhase::executing
                    && journey.view().observation.state == airborne.state
                    && journey.view().observation.owner == airborne.owner,
                "invalid moving edit neither stops nor destroys current execution");
        auto changed = geometry.definition();
        changed.goal.x = 15.5;
        if (rejectAtLanding)
            changed.obstacles.push_back(*Aabb::fromCorners({5, -.5, -2}, {8, .5, 2}));
        require(journey.requestEdit(changed, settings), "airborne edit queued");
        journey.frame(0);
        require(journey.editReport().phase == EditPhase::waitingForStop
                    && journey.view().observation.source == airborne.source,
                "old world remains published during physical stop");
        require(journey.view().observation.owner
                    && journey.view().observation.state == airborne.state,
                "candidate cannot release owner or copy a position");
        require(!journey.plan() && !journey.request(JourneyAction::play),
                "pending edit cannot start another journey");
        for (unsigned i = 0; i < 1000 && journey.editReport().phase == EditPhase::waitingForStop;
             ++i)
            journey.step();
        const auto stopped = journey.view().observation;
        require(!stopped.owner && stopped.state.support && stopped.state.velocity == Vec3{}
                    && stopped.time > airborne.time,
                "old host physically lands before decision");
        require(stopped.state.position != airborne.state.position
                    && stopped.state.position != geometry.definition().spawn,
                "no reset at publication/refusal");
        require(journey.editReport().phase
                    == (rejectAtLanding ? EditPhase::refused : EditPhase::published),
                "admission uses final stopped body, not earlier airborne position");
        require(stopped.source.revision == airborne.source.revision + (rejectAtLanding ? 0 : 1),
                "refused candidate never consumes a published revision");
        require(journey.plan(), "replan explicitly from actual stopped position");
        ready(journey);
        finish(journey);
        require(journey.phase() == JourneyPhase::arrived,
                "route from interrupted physical junction arrives");
    }
}
void editProfiles() {
    auto geometry = scene();
    auto settings = defaultJourneySettings();
    SceneJourney journey(
        geometry, {builder, volumeBuilder}, settings, {1}, *std::pmr::new_delete_resource());
    const auto previous = journey.configuration();
    auto reduced = settings;
    reduced.dash.limits.maximumRange = 4;
    require(journey.requestEdit(geometry.definition(), reduced), "reduced capability requested");
    journey.frame(0);
    require(journey.settings().dash.limits.maximumRange == 4
                && journey.editReport().phase == EditPhase::published,
            "effective edited profile visible");
    require(
        previous.movements().back().entry->description()->limits.maximumRange
                == settings.dash.limits.maximumRange
            && journey.configuration().movements().back().entry->description()->limits.maximumRange
                   == 4
            && previous.movementProvenance()->effective.revision + 1
                   == journey.configuration().movementProvenance()->effective.revision,
        "publication replaces the profile snapshot without mutating retained previous data");
    require(journey.plan(), "restricted edited plan accepted");
    finish(journey);
    require(journey.phase() == JourneyPhase::failed
                && journey.report().search.status == SearchStatus::noPath
                && journey.view().observation.time == 0,
            "edited range produces finite noPath, no fake execution");
    auto wider = geometry.definition();
    wider.platforms[2] = *Aabb::fromCorners({12, -1, -2}, {17, -.5, 2});
    require(journey.requestEdit(wider, settings), "platform and profile edited together");
    journey.frame(0);
    require(journey.editReport().phase == EditPhase::published && journey.plan(),
            "coherent geometry/profile replan");
    ready(journey);
    finish(journey);
    require(journey.phase() == JourneyPhase::arrived && !journey.view().observation.owner,
            "new platform geometry physically navigated");
}
void editResources() {
    CountedMemory memory;
    auto geometry = scene();
    auto settings = defaultJourneySettings();
    SceneJourney journey(geometry, {builder, volumeBuilder}, settings, {1}, memory);
    const auto original = journey.view().observation;
    const auto originalBytes = memory.live;
    auto bounded = geometry.definition();
    bounded.maximumGeometryBytes = 0;
    require(!journey.requestEdit(bounded, settings)
                && journey.editReport().issue == EditIssue::geometryLimit,
            "draft quota checked before retaining/copying vectors");
    for (unsigned i = 0; i < 3; ++i) {
        bounded = geometry.definition();
        if (i == 0)
            bounded.maximumBuildWork = 0;
        else if (i == 1)
            bounded.groundLimits.maximumTemporaryBytes = 0;
        else
            bounded.groundLimits.maximumRetainedBytes = 0;
        require(journey.requestEdit(bounded, settings), "bounded edit request");
        journey.frame(0);
        require(journey.editReport().phase == EditPhase::refused && memory.live == originalBytes,
                "failed candidate releases its PMR allocations and preserves the original profile");
        require(journey.view().observation.source == original.source && journey.physicalUsed() == 0,
                "refusal has no physical grant/effects");
    }
    require(journey.requestEdit(geometry.definition(), settings),
            "valid request after resource refusals");
    journey.frame(0);
    require(journey.editReport().phase == EditPhase::published
                && journey.view().observation.source.revision == original.source.revision + 1,
            "no hidden rebuild/revision after failures");
    const auto retained = memory.live;
    require(retained > 0, "published mesh and resolved profile use supplied resource");
    for (unsigned i = 0; i < 3; ++i) {
        require(journey.requestEdit(geometry.definition(), settings),
                "bounded repeated explicit edit");
        journey.frame(0);
        require(memory.live == retained, "retired candidate/world does not accumulate PMR meshes");
    }
    const auto current = journey.view().observation;
    memory.refuse = true;
    require(journey.requestEdit(geometry.definition(), settings), "allocation fault edit request");
    journey.frame(0);
    memory.refuse = false;
    require(journey.editReport().phase == EditPhase::refused && memory.live == retained
                && journey.view().observation.source == current.source,
            "allocation refusal preserves published mesh without a retry");
    require(journey.view().observation.time == 0 && journey.navigationUsed() == 0,
            "editing alone never grants navigation or physical work");
    PreviewScene exhausted(defaultPreview(),
                           {builder, volumeBuilder},
                           {7, std::numeric_limits<std::uint64_t>::max()},
                           *std::pmr::new_delete_resource());
    SceneJourney terminal(
        exhausted, {builder, volumeBuilder}, settings, {1}, *std::pmr::new_delete_resource());
    require(terminal.requestEdit(exhausted.definition(), settings), "last revision edit requested");
    terminal.frame(0);
    require(terminal.editReport().phase == EditPhase::refused
                && terminal.editReport().issue == EditIssue::revisionExhausted,
            "revision identities never wrap or recycle");
    auto referenceGeometry = scene();
    SceneJourney reference(referenceGeometry,
                           {builder, volumeBuilder},
                           settings,
                           {1},
                           *std::pmr::new_delete_resource());
    require(reference.plan(), "physical budget reference");
    ready(reference);
    reference.step();
    auto scarce = settings;
    scarce.physicalWork = reference.physicalUsed();
    auto heldGeometry = scene();
    SceneJourney held(
        heldGeometry, {builder, volumeBuilder}, scarce, {1}, *std::pmr::new_delete_resource());
    require(held.plan(), "scarce physical plan");
    ready(held);
    held.step();
    const auto owned = held.view().observation;
    require(owned.owner && owned.time > 0, "physical grant exhausted after effects");
    require(held.requestEdit(heldGeometry.definition(), settings),
            "candidate with larger FUTURE grant requested");
    held.frame(0);
    for (unsigned i = 0; i < 3; ++i)
        held.step();
    require(held.editReport().phase == EditPhase::waitingForStop
                && held.phase() == JourneyPhase::failed
                && held.view().observation.owner == owned.owner
                && held.view().observation.source == owned.source
                && held.view().observation.time == owned.time
                && held.physicalUsed() == scarce.physicalWork,
            "candidate settings cannot renew old stop grant or fake release/publication");
}
void gazeAngles() {
    constexpr auto pi = std::numbers::pi;
    const GazeSettings settings{1, 1, .25, .75, 2, 1, 1, 4};
    const GazeAngles current{pi - .1, 0}, free{-pi + .2, .4};
    const auto bounded = advanceGaze(current, free, {}, {}, settings, .1);
    require(std::abs(std::remainder(bounded.yaw - current.yaw, 2 * pi) - .2) < 1e-12
                && bounded.pitch == .1,
            "free look follows shortest yaw across wrap under both rate limits");
    const auto settled = advanceGaze(bounded, free, {}, {}, settings, 1);
    require(settled.yaw == free.yaw && settled.pitch == free.pitch,
            "easy passage preserves a lateral interest");
    const auto above =
        advanceGaze(settled, free, {}, GazeCue{{0, 1, 0}, GazeLandmark::reception, 1}, settings, 2);
    require(above.yaw == settled.yaw && above.pitch == settings.maximumPitch,
            "vertical target preserves azimuth and respects the pitch limit");
    const auto frozen = advanceGaze(settled, free, {}, {}, settings, 0);
    require(frozen.yaw == settled.yaw && frozen.pitch == settled.pitch,
            "zero frame time does not rotate the view");
    const Vec3 eye{1e12, 8, -1e12};
    Camera camera({0, 0, 1, .1, 100, 1});
    const auto view = camera.playerMatrices(1, eye, gazeDirection(above));
    require(view && view->origin == eye && view->view[12] == 0 && view->view[13] == 0
                && view->view[14] == 0 && !camera.playerMatrices(1, eye, {0, 1, 0}),
            "player camera uses the observed eye as local origin with a valid basis");
}

void gazeJourneys() {
    for (const bool mixed : {false, true}) {
        auto geometry = scene(mixed ? defaultMixedPreview() : defaultPreview());
        auto config = mixed ? defaultMixedJourneySettings() : defaultJourneySettings();
        config.gaze->horizon = .75;
        SceneJourney journey(
            geometry, {builder, volumeBuilder}, config, {1}, *std::pmr::new_delete_resource());
        require(journey.plan(), "start authored passage");
        ready(journey);
        bool free = false, takeoff = false, airborne = false, reception = false, aimed = false;
        GazeAngles angles{std::numbers::pi, 0};
        for (unsigned tick = 0; tick < 4096 && journey.phase() != JourneyPhase::arrived; ++tick) {
            const auto state = journey.view();
            require(!state.gazeUnavailable, "complete cue track available");
            const auto eye = state.observation.state.position + Vec3{0, config.gaze->eyeHeight, 0};
            angles = advanceGaze(
                angles, {std::numbers::pi, 0}, eye, state.gaze, *config.gaze, config.physicalStep);
            if (!state.gaze)
                free = true;
            else if (state.gaze->landmark == GazeLandmark::departure) {
                require(state.observation.state.support && state.gaze->timeRemaining > 0
                            && state.gaze->timeRemaining <= config.gaze->horizon,
                        "approach cue comes from supported takeoff within the horizon");
                takeoff = true;
                if (const auto direction = (state.gaze->point - eye).unit())
                    aimed |= dot(gazeDirection(angles), *direction) > .8;
            } else {
                require(takeoff && state.gaze->timeRemaining > 0,
                        "reception cue follows takeoff ahead of observed landing");
                reception = true;
            }
            if (!state.observation.state.support)
                airborne = true;
            journey.step();
            require(journey.phase() != JourneyPhase::failed, "physical route remains executable");
        }
        const auto done = journey.view();
        require(free && takeoff && aimed && airborne && reception
                    && journey.phase() == JourneyPhase::arrived && !done.gaze
                    && done.observation.state.support && !done.observation.owner,
                "camera anticipates takeoff and landing, and arrival is observed independently");
    }
}

void gazeLifecycle() {
    auto geometry = scene();
    auto config = defaultJourneySettings();
    SceneJourney journey(
        geometry, {builder, volumeBuilder}, config, {1}, *std::pmr::new_delete_resource());
    require(journey.plan(), "start route before interruption");
    ready(journey);
    for (unsigned tick = 0;
         tick < 1024 && !(journey.view().gaze && journey.view().observation.owner);
         ++tick)
        journey.step();
    require(journey.view().gaze.has_value() && journey.view().observation.owner,
            "old cue exists under the running route");
    journey.interrupt();
    require(!journey.view().gaze, "interrupt immediately retires the gaze cue");
    finish(journey);
    require(journey.phase() == JourneyPhase::stopped && !journey.view().observation.owner,
            "observed stop permits an edited profile");
    auto changed = config;
    changed.gaze->minimumPassageSpan = 1000;
    require(journey.requestEdit(geometry.definition(), changed), "stage a relaxed gaze profile");
    journey.frame(0);
    require(journey.editReport().phase == EditPhase::published && journey.plan(),
            "edited source is published before replanning");
    ready(journey);
    for (unsigned tick = 0; tick < 4096 && journey.phase() != JourneyPhase::arrived; ++tick) {
        require(!journey.view().gaze && !journey.view().gazeUnavailable,
                "new source never reuses the retired hard passage cues");
        journey.step();
        require(journey.phase() != JourneyPhase::failed, "edited plan stays physically valid");
    }
    require(journey.phase() == JourneyPhase::arrived, "edited route reaches its goal");
}

void gazeLimits() {
    auto geometry = scene(defaultMixedPreview());
    auto config = defaultMixedJourneySettings();
    config.gaze->maximumPassages = 1;
    SceneJourney journey(
        geometry, {builder, volumeBuilder}, config, {1}, *std::pmr::new_delete_resource());
    require(journey.plan(), "prepare a route with more than one demanding passage");
    ready(journey);
    require(journey.view().gazeUnavailable && !journey.view().gaze,
            "cue capacity failure is explicit and publishes no partial track");
    finish(journey);
    require(journey.phase() == JourneyPhase::arrived && !journey.view().observation.owner,
            "presentation quota cannot take over physical execution");
}

void mixedJourneys() {
    const auto definition = defaultMixedPreview();
    auto geometry = scene(definition);
    require(geometry.ground().mesh && geometry.volume().volume
                && geometry.ground().mesh->revision() == geometry.volume().volume->revision(),
            "one scene revision publishes both native providers");
    const auto config = defaultMixedJourneySettings();
    SceneJourney journey(
        geometry, {builder, volumeBuilder}, config, {1}, *std::pmr::new_delete_resource());
    for (const bool reverse : {false, true}) {
        require(journey.plan(reverse), "mixed native source composition starts");
        ready(journey);
        require(journey.report().proposal && journey.report().proposal->phases == 5,
                "mixed search selects ground, transfer, volume, transfer and ground");
        const auto& from = config.mixed->ports[reverse ? 1 : 0];
        const auto& to = config.mixed->ports[reverse ? 0 : 1];
        bool leftSupport = false, reachedAirExit = false;
        std::optional<SourceRevision> owner;
        for (unsigned tick = 0; tick < 256 && journey.phase() != JourneyPhase::arrived; ++tick) {
            journey.step();
            require(journey.phase() != JourneyPhase::failed, "mixed command executes");
            const auto observed = journey.view().observation;
            if (observed.owner) {
                if (!owner)
                    owner = observed.owner;
                require(observed.owner == owner && observed.body.value == 1,
                        "one authority and body through all native phases");
            }
            if (observed.state.position == definition.origin + from.airborne
                && observed.state.velocity == from.departureVelocity)
                leftSupport = !observed.state.support;
            if (observed.state.position == definition.origin + to.airborne
                && observed.state.velocity == to.departureVelocity * -1)
                reachedAirExit = !observed.state.support;
        }
        const auto arrived = journey.view().observation;
        require(journey.phase() == JourneyPhase::arrived && leftSupport && reachedAirExit
                    && arrived.state.position
                           == definition.origin + (reverse ? definition.spawn : definition.goal)
                    && arrived.state.support && arrived.state.velocity == Vec3{} && !arrived.owner,
                "both nonzero air junctions and final support are observed");
    }
}
void mixedRefusals() {
    auto blocked = defaultMixedPreview();
    blocked.obstacles.push_back(*Aabb::fromCorners({3.5, 1.25, -.5}, {4.5, 2, .5}));
    auto geometry = scene(blocked);
    auto config = defaultMixedJourneySettings();
    SceneJourney journey(
        geometry, {builder, volumeBuilder}, config, {1}, *std::pmr::new_delete_resource());
    require(journey.plan(false), "blocked link still builds both native sources");
    finish(journey);
    require(journey.phase() == JourneyPhase::failed
                && journey.report().search.status == SearchStatus::noPath
                && !journey.view().observation.owner && journey.physicalUsed() == 0,
            "the explicit link is rejected by physical search before any command");
    config.navigationWork = 1;
    SceneJourney scarce(
        geometry, {builder, volumeBuilder}, config, {1}, *std::pmr::new_delete_resource());
    require(!scarce.plan(false) && scarce.report().source == SearchSourceStatus::workLimit
                && !scarce.view().observation.owner,
            "mixed source generation consumes the same attempt grant");
}
void mixedPublication() {
    auto definition = defaultMixedPreview();
    auto geometry = scene(definition);
    const auto config = defaultMixedJourneySettings();
    SceneJourney journey(
        geometry, {builder, volumeBuilder}, config, {1}, *std::pmr::new_delete_resource());
    require(journey.plan(false), "mixed plan for publication");
    ready(journey);
    for (unsigned tick = 0; tick < 256; ++tick) {
        journey.step();
        if (journey.currentModel() == "rgn.transfer"
            && journey.view().observation.state.velocity.y < 0)
            break;
    }
    const auto before = journey.view().observation;
    require(before.owner && !before.state.support && before.state.velocity.y < 0,
            "edit is requested during the committed descent");
    definition.obstacles.clear();
    require(journey.requestEdit(definition, config), "mixed geometry edit queues");
    journey.frame(0);
    require(journey.editReport().phase == EditPhase::waitingForStop
                && journey.view().observation.source == before.source
                && journey.view().observation.owner == before.owner,
            "the active landing retains its old scene and authority");
    for (unsigned tick = 0; tick < 256 && journey.editReport().phase == EditPhase::waitingForStop;
         ++tick)
        journey.step();
    const auto published = journey.view().observation;
    require(journey.editReport().phase == EditPhase::published && published.source != before.source
                && published.state.support && !published.owner && published.state.velocity == Vec3{}
                && published.time > before.time,
            "mixed scene publishes only after an observed landing and release");
    require(journey.plan(false), "explicit replan on the published scene");
    ready(journey);
    finish(journey);
    require(journey.phase() == JourneyPhase::arrived
                && journey.view().observation.state.position == definition.origin + definition.goal,
            "replanned route reaches the supported destination");

    require(journey.plan(true), "mixed return for the airborne publication refusal");
    ready(journey);
    for (unsigned tick = 0; tick < 256 && journey.currentModel() != "rgn.flight"; ++tick)
        journey.step();
    const auto flying = journey.view().observation;
    require(journey.currentModel() == "rgn.flight" && flying.owner && !flying.state.support,
            "the second edit is requested during free flight");
    definition.obstacles.push_back(*Aabb::fromCorners({1, 0, 3}, {2, 1, 3.5}));
    require(journey.requestEdit(definition, config), "airborne geometry edit queues");
    journey.frame(0);
    for (unsigned tick = 0; tick < 256 && journey.editReport().phase == EditPhase::waitingForStop;
         ++tick)
        journey.step();
    const auto held = journey.view().observation;
    require(journey.editReport().phase == EditPhase::refused
                && journey.editReport().issue == EditIssue::bodyState
                && held.source == flying.source && !held.state.support
                && held.state.velocity == Vec3{} && !held.owner,
            "airborne rest keeps its original physical scene until support is observed");
}
enum class StopLocation {
    takeoff,
    cruise
};

struct AirborneStop {
    MovementObservation observation;
    SourceRevision oldOwner;
    std::uint64_t physicalWork;
};

AirborneStop stopInAir(SceneJourney& journey, StopLocation location) {
    require(journey.plan(false), "mixed plan starts on the platform");
    ready(journey);
    for (unsigned tick = 0; tick < 256; ++tick) {
        journey.step();
        const auto observed = journey.view().observation;
        if (observed.owner && !observed.state.support
            && (location == StopLocation::takeoff || journey.currentModel() == "rgn.flight")) {
            journey.interrupt();
            finish(journey);
            const auto held = journey.view().observation;
            require(journey.phase() == JourneyPhase::stopped && !held.owner && !held.state.support
                        && held.state.velocity == Vec3{} && held.time > observed.time,
                    "interruption leaves a verified held pose");
            return {held, *observed.owner, journey.physicalUsed()};
        }
    }
    throw std::runtime_error("mixed airborne phase not observed");
}

void checkResume(SceneJourney& journey,
                 const AirborneStop& stop,
                 std::string_view firstModel,
                 Vec3 destination,
                 bool reverse = false) {
    require(journey.plan(reverse), "explicit airborne replan is admitted");
    const auto planning = journey.view().observation;
    require(planning.state == stop.observation.state && planning.time == stop.observation.time
                && planning.source == stop.observation.source
                && planning.version == stop.observation.version && !planning.owner
                && journey.physicalUsed() == stop.physicalWork,
            "planning keeps the old body, clock, scene and physical grant");
    ready(journey);
    const auto proposed = journey.view();
    require(!proposed.prediction.empty()
                && proposed.prediction.front().from == planning.state.position
                && proposed.observation.time == planning.time && !proposed.observation.owner,
            "prepared recovery starts at the exact observed position");
    journey.step();
    const auto started = journey.view().observation;
    require(started.owner && started.owner != stop.oldOwner && started.source == planning.source
                && started.body.value == planning.body.value && started.time > planning.time
                && journey.currentModel() == firstModel,
            "a fresh owner starts the expected physical phase from the observed state");
    finish(journey);
    const auto arrived = journey.view().observation;
    if (journey.phase() == JourneyPhase::failed) {
        const auto report = journey.report();
        std::fprintf(stderr,
                     "mixed recovery failed: %.*s issue=%d movement=%d at %.17g,%.17g,%.17g\n",
                     static_cast<int>(report.problem.size()),
                     report.problem.data(),
                     static_cast<int>(report.execution.issue),
                     static_cast<int>(report.execution.movement),
                     arrived.state.position.x,
                     arrived.state.position.y,
                     arrived.state.position.z);
    }
    require(journey.phase() == JourneyPhase::arrived && arrived.source == planning.source
                && !arrived.owner && arrived.state.support && arrived.state.velocity == Vec3{}
                && arrived.state.position == destination && arrived.time > started.time,
            "resumed trajectory lands at the supported goal");
}

void mixedResume(StopLocation location) {
    const auto definition = defaultMixedPreview();
    auto geometry = scene(definition);
    SceneJourney journey(geometry,
                         {builder, volumeBuilder},
                         defaultMixedJourneySettings(),
                         {1},
                         *std::pmr::new_delete_resource());
    const auto stopped = stopInAir(journey, location);
    const auto& volume = *geometry.volume().volume;
    const auto local = stopped.observation.state.position - volume.origin();
    const auto inside = volume.bounds().classify(local) == PointRelation::inside;
    require(inside == (location == StopLocation::cruise),
            "hold is in the expected coverage region");
    checkResume(journey,
                stopped,
                inside ? "rgn.flight" : "rgn.transfer",
                definition.origin + definition.goal);
}

struct LocateFault {
    std::optional<Vec3> position;
    VolumeStatus status;
};

class FaultVolume final : public Volume {
public:
    FaultVolume(std::unique_ptr<Volume> base, const std::optional<LocateFault>& fault)
        : base_(std::move(base)), fault_(fault) {}
    SourceRevision revision() const noexcept override {
        return base_->revision();
    }
    Aabb bounds() const noexcept override {
        return base_->bounds();
    }
    Vec3 origin() const noexcept override {
        return base_->origin();
    }
    VolumeSettings settings() const noexcept override {
        return base_->settings();
    }
    bool fullyKnown() const noexcept override {
        return base_->fullyKnown();
    }
    const VolumeBuildStatistics& statistics() const noexcept override {
        return base_->statistics();
    }
    VolumeCellResult locate(Vec3 position, WorkContext& context) const override {
        if (!fault_ || (fault_->position && position != *fault_->position))
            return base_->locate(position, context);
        if (fault_->status == VolumeStatus::workLimit) {
            static_cast<void>(context.work.consume(context.work.limit() - context.work.used()));
            static_cast<void>(context.work.consume(1));
        }
        return {fault_->status, {}, {}};
    }
    VolumeCellResult cell(VolumeCellId id, std::size_t bytes, WorkContext& context) const override {
        return base_->cell(id, bytes, context);
    }
    VolumeVisitResult visit(const Aabb& bounds,
                            VolumeCellSink& sink,
                            std::size_t bytes,
                            WorkContext& context) const override {
        return base_->visit(bounds, sink, bytes, context);
    }
    VolumeRegionResult
    classify(const Aabb& bounds, std::size_t bytes, WorkContext& context) const override {
        return base_->classify(bounds, bytes, context);
    }

private:
    std::unique_ptr<Volume> base_;
    const std::optional<LocateFault>& fault_;
};

class FaultVolumeBuilder final : public VolumeBuilder {
public:
    std::optional<LocateFault> fault;
    VolumeBuildResult build(VolumeGeometry& geometry,
                            const VolumeBuildInput& input,
                            VolumeSettings settings,
                            VolumeBuildLimits limits,
                            WorkBudget& work,
                            std::pmr::memory_resource& memory) const override {
        auto result = volumeBuilder.build(geometry, input, settings, limits, work, memory);
        if (result.volume)
            result.volume = std::make_unique<FaultVolume>(std::move(result.volume), fault);
        return result;
    }
};

void checkHeld(SceneJourney& journey, const AirborneStop& stop) {
    const auto refused = journey.view().observation;
    require(journey.phase() == JourneyPhase::failed && refused.state == stop.observation.state
                && refused.source == stop.observation.source
                && refused.time == stop.observation.time && !refused.owner
                && journey.physicalUsed() == stop.physicalWork,
            "refused recovery preserves the held body and its old physical budget");
    journey.step();
    const auto still = journey.view().observation;
    require(still.state == refused.state && still.time > refused.time
                && journey.physicalUsed() > stop.physicalWork,
            "holding keeps using the previous grant after a planning refusal");
}

void recoveryCoverage() {
    FaultVolumeBuilder volume;
    auto& memory = *std::pmr::new_delete_resource();
    PreviewScene geometry(defaultVolumePreview(), {builder, volume}, {1, 1}, memory);
    auto options = defaultVolumeJourneySettings();
    options.resumeAfterDeviation = true;
    SceneJourney journey(geometry, {builder, volume}, options, {1}, memory);
    require(journey.plan(), "initial route uses available Volume data");
    ready(journey);
    journey.step();
    const auto before = journey.view().observation;
    require(before.owner && journey.disturb({0, 0, .25}), "disturb the moving Volume body");
    journey.step();
    require(journey.phase() == JourneyPhase::stopping, "the disturbance requests a brake");
    volume.fault = LocateFault{{}, VolumeStatus::missingData};
    finish(journey);
    const auto report = journey.report();
    const auto actual = journey.view().observation;
    require(report.phase == JourneyPhase::failed && report.source == SearchSourceStatus::missingData
                && report.recovery && report.recovery->phase == JourneyRecoveryPhase::refused
                && report.recovery->stop && !actual.owner
                && actual.state == report.recovery->stop->state && actual.time > before.time,
            "missing planning coverage keeps the observed stop and refuses arrival");
}

void mixedAutomaticRefusals() {
    for (const auto fault : {VolumeStatus::missingData, VolumeStatus::workLimit}) {
        FaultVolumeBuilder volume;
        auto& memory = *std::pmr::new_delete_resource();
        PreviewScene geometry(defaultMixedPreview(), {builder, volume}, {1, 1}, memory);
        auto options = defaultMixedJourneySettings();
        options.resumeAfterDeviation = true;
        SceneJourney journey(geometry, {builder, volume}, options, {1}, memory);
        require(journey.plan(), "the first mixed plan sees all its volume");
        ready(journey);
        for (unsigned tick = 0; tick < 256 && journey.currentModel() != "rgn.flight"; ++tick)
            journey.step();
        const auto before = journey.view().observation;
        require(journey.currentModel() == "rgn.flight" && before.owner && !before.state.support
                    && journey.disturb({0, 0, .25}),
                "inject a mid-flight deviation under the original owner");
        journey.step();
        require(journey.phase() == JourneyPhase::stopping, "the old owner requests a brake");
        const auto physical = journey.physicalUsed();
        volume.fault = LocateFault{{}, fault};
        finish(journey);
        const auto report = journey.report();
        const auto stopped = journey.view().observation;
        const bool refused = fault == VolumeStatus::missingData
                                 ? report.source == SearchSourceStatus::missingData
                                 : report.navigation.issue == NavigationIssue::workLimit
                                       && report.navigationWork == options.navigationWork;
        require(report.phase == JourneyPhase::failed && refused && report.recovery
                    && report.recovery->phase == JourneyRecoveryPhase::refused
                    && report.recovery->stop && !stopped.owner && !stopped.state.support
                    && stopped.state == report.recovery->stop->state
                    && stopped.time == report.recovery->stop->time && stopped.time > before.time
                    && stopped.state.velocity == Vec3{} && report.physicalWork > physical,
                "automatic refusal preserves the observed hold and cumulative budgets");
        journey.step();
        require(journey.phase() == JourneyPhase::failed && !journey.view().observation.owner
                    && journey.view().observation.state == stopped.state
                    && journey.navigationUsed() == report.navigationWork
                    && journey.physicalUsed() > report.physicalWork,
                "only the physical hold remains after a missing or exhausted plan");
    }
}

void mixedResumeRefusals() {
    const auto config = defaultMixedJourneySettings();
    for (const auto status : {VolumeStatus::missingData, VolumeStatus::workLimit}) {
        FaultVolumeBuilder volume;
        auto& memory = *std::pmr::new_delete_resource();
        PreviewScene geometry(defaultMixedPreview(), {builder, volume}, {1, 1}, memory);
        SceneJourney journey(geometry, {builder, volume}, config, {1}, memory);
        const auto stopped = stopInAir(journey, StopLocation::cruise);
        volume.fault = LocateFault{
            stopped.observation.state.position - geometry.volume().volume->origin(), status};
        if (journey.plan(false))
            finish(journey);
        const auto report = journey.report();
        const auto source = status == VolumeStatus::missingData ? SearchSourceStatus::missingData
                                                                : SearchSourceStatus::workLimit;
        const auto search = status == VolumeStatus::missingData ? SearchStatus::missingData
                                                                : SearchStatus::workLimit;
        require(report.source == source || report.search.status == search
                    || (status == VolumeStatus::workLimit
                        && report.navigation.issue == NavigationIssue::workLimit),
                "native anchor distinguishes unavailable data and work exhaustion");
        checkHeld(journey, stopped);
    }

    for (bool obstructed : {false, true}) {
        auto definition = defaultMixedPreview();
        definition.volume->bounds = Aabb::fromCorners({0, 2.5, -2}, {16, 4.125, 2});
        if (obstructed)
            definition.obstacles.push_back(*Aabb::fromCorners({3.6, 4.55, -.1}, {3.79, 4.6, .1}));
        auto geometry = scene(definition);
        SceneJourney journey(
            geometry, {builder, volumeBuilder}, config, {1}, *std::pmr::new_delete_resource());
        const auto stopped = stopInAir(journey, StopLocation::takeoff);
        if (obstructed) {
            require(journey.plan(true), "known recovery geometry is searched");
            finish(journey);
            require(journey.report().search.status == SearchStatus::noPath,
                    "known obstacle rejects the recovery that otherwise reaches the exit");
            checkHeld(journey, stopped);
        } else {
            checkResume(
                journey, stopped, "rgn.transfer", definition.origin + definition.spawn, true);
        }
    }
}

void mixedResumePublication() {
    auto definition = defaultMixedPreview();
    auto geometry = scene(definition);
    const auto config = defaultMixedJourneySettings();
    SceneJourney journey(
        geometry, {builder, volumeBuilder}, config, {1}, *std::pmr::new_delete_resource());
    const auto stopped = stopInAir(journey, StopLocation::cruise);
    require(journey.plan(false), "airborne plan for publication");
    ready(journey);
    for (unsigned tick = 0; tick < 256; ++tick) {
        journey.step();
        if (journey.currentModel() == "rgn.transfer"
            && journey.view().observation.state.velocity.y < 0)
            break;
    }
    const auto landing = journey.view().observation;
    require(landing.owner && landing.owner != stopped.oldOwner && !landing.state.support
                && journey.currentModel() == "rgn.transfer" && landing.state.velocity.y < 0,
            "new owner is descending on the original scene");
    definition.obstacles.clear();
    require(journey.requestEdit(definition, config), "edit queues during resumed landing");
    journey.frame(0);
    require(journey.editReport().phase == EditPhase::waitingForStop
                && journey.view().observation.owner == landing.owner
                && journey.view().observation.source == landing.source,
            "resumed descent retains ownership and its authorized geometry");
    for (unsigned tick = 0; tick < 256 && journey.editReport().phase == EditPhase::waitingForStop;
         ++tick)
        journey.step();
    const auto published = journey.view().observation;
    require(journey.editReport().phase == EditPhase::published && published.source != landing.source
                && published.state.support && !published.owner && published.time > landing.time,
            "publication follows actual resumed landing and release");
}
}
int main(int argc, char** argv) {
    try {
        const std::string_view category = argc > 1 ? argv[1] : "";
        if (category == "profile-corridor" || category == "profile-corridor-frames") {
            require(argc == 4, "corridor profile mode and repetitions");
            profileCorridor(argv[2], argv[3], category == "profile-corridor-frames");
            return 0;
        }
        if (category == "profile-partial-frames") {
            require(argc == 4, "partial frame profile mode and repetitions");
            profilePartialFrames(argv[2], argv[3]);
            return 0;
        }
        require(argc == 2, "studio journey category");
        if (category == "journeys")
            journeys();
        else if (category == "segments")
            inspectRuns();
        else if (category == "links")
            linkInspection();
        else if (category == "corridor-geometry")
            corridorGeometry();
        else if (category == "corridor-journeys")
            corridorJourneys();
        else if (category == "corridor-edit")
            corridorEdit();
        else if (category == "rank-ground")
            rankedDestinations(SceneDomain::ground);
        else if (category == "rank-volume")
            rankedDestinations(SceneDomain::volume);
        else if (category == "rank-mixed")
            rankedDestinations(SceneDomain::mixed);
        else if (category == "rank-resources")
            rankedDestinationResources();
        else if (category == "partial-ground")
            partialRoute(SceneDomain::ground);
        else if (category == "partial-volume")
            partialRoute(SceneDomain::volume);
        else if (category == "partial-mixed")
            partialRoute(SceneDomain::mixed);
        else if (category == "partial-mixed-air")
            partialRoute(SceneDomain::mixed, false, true);
        else if (category == "partial-refusals")
            partialRoute(SceneDomain::volume, true);
        else if (category == "controls")
            controls();
        else if (category == "clock")
            simulationClock();
        else if (category == "profiles")
            profiles();
        else if (category == "resources")
            resources();
        else if (category == "compound-body")
            compoundBody();
        else if (category == "gaze-angles")
            gazeAngles();
        else if (category == "gaze-journeys")
            gazeJourneys();
        else if (category == "gaze-lifecycle")
            gazeLifecycle();
        else if (category == "gaze-limits")
            gazeLimits();
        else if (category == "mixed-journeys")
            mixedJourneys();
        else if (category == "mixed-refusals")
            mixedRefusals();
        else if (category == "mixed-publication")
            mixedPublication();
        else if (category == "resume-flight")
            mixedResume(StopLocation::cruise);
        else if (category == "resume-entry")
            mixedResume(StopLocation::takeoff);
        else if (category == "resume-refusals") {
            mixedResumeRefusals();
            recoveryCoverage();
        } else if (category == "resume-publication")
            mixedResumePublication();
        else if (category == "resume-automatic-refusals")
            mixedAutomaticRefusals();
        else if (category == "edit-admission")
            editAdmission();
        else if (category == "edit-publication")
            editPublication();
        else if (category == "edit-cycle")
            editCycle();
        else if (category == "edit-profiles")
            editProfiles();
        else if (category == "edit-resources")
            editResources();
        else
            throw std::runtime_error("unknown journey category");
        std::printf("studio journey %s: passed\n", argv[1]);
        return 0;
    } catch (const std::exception& e) {
        std::fprintf(stderr, "studio journey: %s\n", e.what());
        return 1;
    }
}
