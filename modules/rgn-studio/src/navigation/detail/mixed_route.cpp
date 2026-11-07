// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "mixed_route.h"
#include "simulation/movement_descriptions.h"
#include <rgn/planning/joined_movement.h>
#include <algorithm>
#include <stdexcept>

namespace rgn::studio::navigation_detail {
namespace {
// One exact world state alongside the supported graph. Native IDs and edges
// are unchanged. Only JoinedMovementSource supplies its declared outgoing
// links. The join owns the attempt revision, and the child guards staleness.
class ObservedStart final : public MovementSource {
public:
    ObservedStart(GroundMovementSource& ground, MovementState observed) noexcept
        : ground_(ground), observed_(observed), id_{ground.states().size()} {}
    SearchState id() const noexcept {
        return id_;
    }
    SourceRevision revision() const noexcept override {
        return ground_.revision();
    }
    SearchSourceStatus exhaustionStatus() const noexcept override {
        return ground_.exhaustionStatus();
    }
    MovementNodeResult state(SearchState state, WorkContext& context) override {
        if (state != id_)
            return ground_.state(state, context);
        if (!context.work.consume(1))
            return {SearchSourceStatus::workLimit, {}};
        return {SearchSourceStatus::ready, observed_};
    }
    SearchSourceStatus
    expand(SearchState state, MovementTransitionSink& sink, WorkContext& context) override {
        if (state != id_)
            return ground_.expand(state, sink, context);
        return context.work.consume(1) ? SearchSourceStatus::ready : SearchSourceStatus::workLimit;
    }
    MovementLookup describe(SearchAction action, WorkContext& context) override {
        return ground_.describe(action, context);
    }

private:
    GroundMovementSource& ground_;
    MovementState observed_;
    SearchState id_;
};
struct MixedSource {
    std::unique_ptr<GroundMovementSource> ground;
    std::unique_ptr<MovementSource> volume;
    std::optional<ObservedStart> observedStart;
    std::array<MovementSourceLink, 3> links;
    std::optional<JoinedMovementSource> joined;
};
}

NavigationBuild planMixedRoute(NavigationBuilder& composer,
                               const PreviewScene& scene,
                               const JourneySettings& settings,
                               simulation::SceneWorld& world,
                               const NavigationConfiguration& configuration,
                               const MixedRouteRequest& request,
                               WorkContext& context) {
    const auto& [body, initial, terminal, reverse, revision] = request;
    if (!settings.mixed || !settings.volume || !scene.ground().mesh || !scene.volume().volume)
        return {{NavigationIssue::invalidSettings}, {}};
    if (world.revision() != scene.revision())
        return {{NavigationIssue::stale}, {}};
    if (!terminal.support)
        return {{NavigationIssue::unsupported}, {}};
    const auto& departure = settings.mixed->ports[reverse ? 1 : 0];
    const auto& arrival = settings.mixed->ports[reverse ? 0 : 1];
    const auto origin = scene.definition().origin;
    const auto& volumeGeometry = *scene.volume().volume;
    MovementState volumeStart{departure.airborne, departure.departureVelocity, {}, 0};
    bool recovery = false;
    if (!initial.support) {
        const auto reference = Aabb::fromCorners(initial.position, initial.position);
        const auto bounds =
            reference ? simulation::outerBodyBox(*reference, world.physics.shape.envelope())
                      : std::nullopt;
        if (!bounds)
            return {{NavigationIssue::source, SearchSourceStatus::numericRange}, {}};
        if (!world.admits(*bounds))
            return {{NavigationIssue::source, SearchSourceStatus::missingData}, {}};
        const simulation::ForceMotion observed{initial.position, initial.velocity, {}, {}, 0};
        simulation::ForceTrajectory pose(observed, 0, 0);
        const auto admitted = world.validateActual(body, pose, context);
        if (admitted.status != MovementStatus::ready)
            return {{NavigationIssue::movement,
                     SearchSourceStatus::ready,
                     SearchCreationStatus::ready,
                     admitted.status,
                     admitted.refusal},
                    {}};
        if (admitted.source != scene.revision())
            return {{NavigationIssue::stale}, {}};
        if (admitted.coverage != MovementCoverage::wholeMovement)
            return {{NavigationIssue::unsupported}, {}};
        const auto local = initial.position - volumeGeometry.origin();
        if (!local.finite())
            return {{NavigationIssue::source, SearchSourceStatus::numericRange}, {}};
        recovery = volumeGeometry.bounds().classify(local) == PointRelation::outside;
        if (!recovery) {
            if (local + volumeGeometry.origin() != initial.position)
                return {{NavigationIssue::source, SearchSourceStatus::numericRange}, {}};
            volumeStart = {local, initial.velocity, {}, initial.hostState};
        }
    }
    std::array<MovementState, 4> anchors;
    std::size_t anchorCount = 0;
    const auto add = [&](MovementState state) {
        const SearchState id{anchorCount};
        anchors[anchorCount++] = state;
        return id;
    };
    SearchState start;
    if (initial.support)
        start = add(initial);
    const auto goal = add(terminal);
    SearchState launch;
    const auto portState = [&](const MixedPort& port) {
        const auto position = origin + port.supported;
        return MovementState{position, {}, world.contact(position, {}), 0};
    };
    if (!context.work.consume(world.platforms.size())
        || (initial.support && !context.work.consume(world.platforms.size())))
        return {{NavigationIssue::source, SearchSourceStatus::workLimit}, {}};
    const auto landingState = portState(arrival);
    if (!landingState.support)
        return {{NavigationIssue::movement,
                 SearchSourceStatus::ready,
                 SearchCreationStatus::ready,
                 MovementStatus::refused,
                 MovementRefusal::support},
                {}};
    if (initial.support) {
        const auto launchState = portState(departure);
        if (!launchState.support)
            return {{NavigationIssue::movement,
                     SearchSourceStatus::ready,
                     SearchCreationStatus::ready,
                     MovementStatus::refused,
                     MovementRefusal::support},
                    {}};
        launch = add(launchState);
    }
    const auto landing = add(landingState);
    const auto choice = [&](std::string_view key) {
        const auto models = configuration.movements();
        const auto selected = std::ranges::find_if(
            models, [key](const auto& entry) { return entry.entry->key() == key; });
        if (selected == models.end())
            throw std::logic_error("Missing selected mixed movement");
        return selected->entry->choice();
    };
    const std::array groundChoices{choice(simulation::demonstration::keys::walk)},
        airChoices{choice(simulation::demonstration::keys::flight)};
    const auto link = choice(simulation::demonstration::keys::transfer);
    auto ground = buildGroundMovementSource(*scene.ground().mesh,
                                            world,
                                            groundChoices,
                                            body,
                                            settings.generation,
                                            settings.sourceLimits,
                                            scene.revision(),
                                            context.work,
                                            context.memory,
                                            std::span(anchors).first(anchorCount));
    if (!ground.source)
        return {{NavigationIssue::source, ground.status}, {}};
    auto volume =
        buildVolumeMovementSource(volumeGeometry,
                                  volumeStart,
                                  {arrival.airborne, arrival.departureVelocity * -1, {}, 0},
                                  settings.volume->variants,
                                  airChoices,
                                  body,
                                  settings.volume->source,
                                  scene.revision(),
                                  context.work,
                                  context.memory);
    if (!volume.source)
        return {{NavigationIssue::source, volume.status}, {}};
    const auto airStart =
        JoinedMovementSource::stateId(MovementSourceSlot::second, volume.initialState);
    const auto airEnd = JoinedMovementSource::stateId(MovementSourceSlot::second, volume.goalState);
    if (!airStart || !airEnd || (initial.support && *airStart == *airEnd))
        return {{NavigationIssue::invalidInput}, {}};
    // One O(1) control block and alias under the planning resource. The
    // NavigationPlan owns the joined graph until the plan retires. Child
    // graphs and search records keep their own existing quotas.
    auto source = std::allocate_shared<MixedSource>(
        std::pmr::polymorphic_allocator<MixedSource>(&context.memory));
    source->ground = std::move(ground.source);
    source->volume = std::move(volume.source);
    MovementSource* worldSource = source->ground.get();
    std::size_t linkCount = 0;
    const auto connect = [&](SearchState from, SearchState to) {
        source->links[linkCount++] = {from, to, link.model, link.durations.front()};
    };
    if (initial.support) {
        connect(launch, *airStart);
    } else if (recovery) {
        // At most one world state and two recovery links. No copy of Ground
        // or Volume adjacency; both proposals receive the usual swept proof.
        source->observedStart.emplace(*source->ground, initial);
        worldSource = &*source->observedStart;
        start = source->observedStart->id();
        connect(start, *airStart);
        if (*airStart != *airEnd)
            connect(start, *airEnd);
    } else {
        start = *airStart;
    }
    connect(*airEnd, landing);
    auto joined = JoinedMovementSource::build({*worldSource, {}},
                                              {*source->volume, volumeGeometry.origin()},
                                              std::span(source->links).first(linkCount),
                                              body,
                                              revision,
                                              context);
    if (!joined.source)
        return {{NavigationIssue::source, joined.status}, {}};
    source->joined.emplace(std::move(*joined.source));
    // The host has already consumed the profile selection in its sources.
    // Give the advanced-source builder the same navigation values only.
    const auto searchSettings = NavigationConfigurationBuilder()
                                    .common(configuration.values(), scene.revision())
                                    .requestPolicy({})
                                    .resolve(revision, settings.maximumStrategyKeyLength);
    if (!searchSettings.configuration)
        return {{NavigationIssue::invalidSettings}, {}};
    std::shared_ptr<MovementSource> graph(source, &*source->joined);
    return composer.configuration(*searchSettings.configuration)
        .source(std::move(graph), start, initial == terminal ? start : goal)
        .build(initial, terminal, revision, context.work, context.memory);
}
}
