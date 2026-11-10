// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/version.h>
#include <rgn/motion/neighborhood.h>
#include <rgn/motion/avoidance.h>
#include <rgn/motion/coordination.h>
#include <rgn/world/geometry.h>
#include <rgn/world/rigid_rotation.h>
#include <rgn/world/volume.h>
#include <rgn/planning/volume_search.h>
#include <rgn/planning/volume_movement.h>
#include <rgn/planning/search_registry.h>
#include <rgn/planning/search_graph.h>
#include <rgn/planning/incremental_search.h>
#include <rgn/planning/movement_graph.h>
#include <rgn/planning/joined_movement.h>
#include <rgn/planning/regional_movement.h>
#include <rgn/planning/regional_route.h>
#include <rgn/planning/coordination_schedule.h>
#include <rgn/navigation/coordination_permit.h>
#include <rgn/navigation/coordination_replay.h>
#include <rgn/navigation/regional_route.h>
#include <rgn/planning/ground_search.h>
#include <rgn/movement/movement_builder.h>
#include <rgn/movement/movement_sequence.h>
#include <rgn/movement/movement_catalogue.h>
#include <rgn/planning/ground_movement.h>
#include <rgn/navigation/execution.h>
#include <rgn/navigation/navigation.h>
#include <rgn/navigation/profile.h>
#include <rgn/navigation/path_following.h>
#include <rgn/support/interval_arithmetic.h>
#include <rgn/support/quota_resource.h>

#include <cstdio>
#include <array>
#include <span>
#include <cmath>
#include <type_traits>

// Compile-only assertions verify transitive C++20 and self-contained public
// metadata through both the build-tree and independently installed package.
constexpr auto versionText = std::span{rgn::version::text};
static_assert(!versionText.empty());
static_assert(versionText.back() == '\0');
static_assert(!std::is_copy_constructible_v<rgn::QuotaResource>);
static_assert(!std::is_move_constructible_v<rgn::QuotaResource>);

namespace {
struct AdditiveFixture final : rgn::SearchSpace {
    rgn::SourceRevision revision() const noexcept override {
        return {61, 1};
    }
    rgn::SearchEvaluation evaluate(rgn::SearchState s, rgn::WorkContext&) override {
        return {rgn::SearchSourceStatus::ready, s.value == 3, 0};
    }
    rgn::SearchSourceStatus
    expand(rgn::SearchState s, rgn::SearchTransitionSink& sink, rgn::WorkContext&) override {
        if (s.value < 3)
            static_cast<void>(
                sink.offer({{s.value + 1}, {s.value}, s.value == 0 ? 1. : std::ldexp(1., -53), 0}));
        return rgn::SearchSourceStatus::ready;
    }
};
struct InitialGoal final : rgn::SearchSpace {
    rgn::SourceRevision revision() const noexcept override {
        return {1, 1};
    }
    rgn::SearchEvaluation evaluate(rgn::SearchState, rgn::WorkContext&) override {
        return {rgn::SearchSourceStatus::ready, true, 0};
    }
    rgn::SearchSourceStatus
    expand(rgn::SearchState, rgn::SearchTransitionSink&, rgn::WorkContext&) override {
        return rgn::SearchSourceStatus::ready;
    }
};
struct MissingRegion final : rgn::RegionalMovementProvider {
    rgn::RegionalMovementLoad
    load(rgn::SourceRevision, rgn::WorkBudget&, std::pmr::memory_resource&) override {
        return {rgn::SearchSourceStatus::missingData, {}};
    }
};
// SDK linkage fixture only: point body, empty world, controlled translation.
// No floor/contact or execution qualification is inferred from this fixture.
struct EmptyWorld final : rgn::MovementWorld {
    rgn::SourceRevision revision() const noexcept override {
        return {8, 1};
    }
    rgn::Vec3 gravity() const noexcept override {
        return {};
    }
    rgn::MovementBodyCheck validate(const rgn::MovementCandidate& candidate,
                                    rgn::MovementTrajectory& path,
                                    rgn::WorkContext&) override {
        const auto bounds = path.bounds(0, path.duration());
        return {candidate.request().body.value == 1 ? bounds.status
                                                    : rgn::MovementStatus::unsupported,
                rgn::MovementRefusal::none,
                rgn::MovementCoverage::wholeMovement,
                revision()};
    }
};
struct MeshSampler final : rgn::GroundStateSampler {
    rgn::SourceRevision revision() const noexcept override {
        return {10, 1};
    }
    rgn::SearchSourceStatus sample(const rgn::GroundMesh& mesh,
                                   std::uint32_t polygon,
                                   rgn::Vec3 local,
                                   rgn::GroundStateSink& sink,
                                   rgn::WorkContext&) override {
        const auto position = mesh.frame().toWorld(local);
        if (!position)
            return rgn::SearchSourceStatus::numericRange;
        return sink.offer({*position, {}, rgn::MovementSupport{polygon}, 0})
                   ? rgn::SearchSourceStatus::ready
                   : rgn::SearchSourceStatus::invalid;
    }
};
struct FreeVolume final : rgn::VolumeGeometry {
    rgn::SourceRevision revision() const noexcept override {
        return {18, 1};
    }
    rgn::VolumeCheck classify(const rgn::Aabb&, rgn::WorkContext&) override {
        return {rgn::VolumeStatus::ready, rgn::VolumeRegion::free};
    }
};
struct EndpointFixture final : rgn::MovementEndpointQueries {
    rgn::SourceRevision revision() const noexcept override {
        return {24, 1};
    }
    rgn::MovementEndpointResult resolve(rgn::MovementEndpointQuery,
                                        const rgn::MovementEndpointContext& c,
                                        rgn::WorkContext&) override {
        return {rgn::MovementStatus::ready,
                rgn::MovementRefusal::none,
                rgn::MovementState{
                    (c.initial.position + c.sequence.terminal.position) * .5, {}, {}, 0}};
    }
};
// SDK linkage only: immutable two-state directed graph, no physical claims.
struct PackageGraph final : rgn::RevisableSearchGraph {
    rgn::SourceRevision version;
    double cost;
    PackageGraph(rgn::SourceRevision v, double c) : version(v), cost(c) {}
    rgn::SourceRevision revision() const noexcept override {
        return version;
    }
    rgn::SearchPresence presence(rgn::SearchState state, rgn::WorkContext&) const override {
        return {rgn::SearchSourceStatus::ready, state.value < 2};
    }
    rgn::SearchBound
    estimate(rgn::SearchState, rgn::SearchState, rgn::WorkContext&) const override {
        return {rgn::SearchSourceStatus::ready, 0};
    }
    rgn::SearchSourceStatus arcs(rgn::SearchState state,
                                 rgn::SearchAdjacency direction,
                                 rgn::SearchArcSink& sink,
                                 rgn::WorkContext& context) const override {
        if ((direction == rgn::SearchAdjacency::outgoing && state.value == 0)
            || (direction == rgn::SearchAdjacency::incoming && state.value == 1)) {
            if (!context.work.consume(1))
                return rgn::SearchSourceStatus::workLimit;
            static_cast<void>(sink.offer({{0}, {1}, {1}, cost, 0}));
        }
        return rgn::SearchSourceStatus::ready;
    }
    rgn::SearchSourceStatus exhaustionStatus() const noexcept override {
        return rgn::SearchSourceStatus::ready;
    }
};
}

struct PackagePhasePolicy final : rgn::MovementPhasePolicy {
    rgn::SourceRevision revision() const noexcept override {
        return {85, 1};
    }
    rgn::SourceRevision inputRevision() const noexcept override {
        return {68, 1};
    }
    rgn::MovementPhaseTarget target(const rgn::MovementPhaseContext& context,
                                    rgn::WorkContext&) const override {
        const auto& candidate = context.guide.phases()[context.phase].candidate;
        return {
            {rgn::MovementStatus::ready, rgn::MovementRefusal::none, candidate.request().terminal},
            candidate.program().cost};
    }
};
int main() {
    using enum rgn::CardinalAxis;
    constexpr auto turn = rgn::CardinalRotation::fromAxes(positiveY, negativeZ, negativeX);
    static_assert(turn && turn->rotate({3, 5, 7}) == rgn::Vec3{-7, 3, -5});
    const auto first = rgn::JoinedMovementSource::stateId(rgn::MovementSourceSlot::first, {0});
    const auto second = rgn::JoinedMovementSource::stateId(rgn::MovementSourceSlot::second, {0});
    if (!first || !second || first == second)
        return 79;
    MissingRegion provider;
    rgn::WorkBudget loadWork(4);
    const auto window =
        rgn::RegionalMovementWindow::build(provider,
                                           {{{2, 1}, {0}}, {{3, 1}, {0}}, {}, {1}, {4, 1}},
                                           0,
                                           loadWork,
                                           *std::pmr::new_delete_resource());
    if (window.status != rgn::SearchSourceStatus::missingData || window.window)
        return 110;
    const auto bounds = rgn::Aabb::fromCorners({-1, -2, -3}, {1, 2, 3});
    if (!bounds || bounds->center() != rgn::Vec3{} || rgn::Vec3{3, 4, 0}.length() != 5)
        return 2;
    InitialGoal source;
    rgn::WorkBudget work(32);
    rgn::SearchRegistry registry;
    for (const auto strategy : {rgn::searchAlgorithms::aStar, rgn::searchAlgorithms::dijkstra}) {
        auto created = registry.create(
            strategy, source, {0}, work, {1, 1, 4096}, *std::pmr::new_delete_resource());
        if (!created.query || created.query->advance(1).status != rgn::SearchStatus::found)
            return 3;
    }
    // Installed-package regression: force linkage of the Ground implementation
    // and its locally integrated backend through the public SDK only.
    const std::array<rgn::Triangle, 2> floor{
        {{{0, 0, 0}, {0, 0, 10}, {10, 0, 10}}, {{0, 0, 0}, {10, 0, 10}, {10, 0, 0}}}};
    rgn::WorkBudget groundWork(2000000);
    rgn::RecastGroundBuilder builder;
    auto ground = builder.build({floor,
                                 {{0, 0, 0}, rgn::GroundUpAxis::positiveY},
                                 *rgn::Aabb::fromCorners({-1, -1, -1}, {11, 5, 11}),
                                 {7, 1}},
                                {.5, .25, 2, .5, .5, 45, 1.3F, 12, 0, 0, 6, .0001},
                                {1 << 24, 1 << 20, 1 << 16},
                                groundWork,
                                *std::pmr::new_delete_resource());
    if (ground.status != rgn::GroundBuildStatus::built || !ground.mesh)
        return 4;
    rgn::GroundSearchSpace topology(*ground.mesh, 0, {7, 2});
    auto linked = registry.create(rgn::searchAlgorithms::aStar,
                                  topology,
                                  {0},
                                  groundWork,
                                  {1, 1, 4096},
                                  *std::pmr::new_delete_resource());
    if (!linked.query || linked.query->advance(1).status != rgn::SearchStatus::found)
        return 5;
    const auto controlled =
        rgn::MovementBuilder()
            .kinematics({10, 20, 10, 5}, rgn::MovementMetric::spatial)
            .objective({1, 0, 0})
            .contacts(rgn::MovementContact::endpointSupport, rgn::EndpointSupport::any)
            .velocityTransfer(std::nullopt)
            .controlAcceleration(std::nullopt);
    auto model = controlled.build({9, 1});
    if (model.status != rgn::MovementStatus::ready || !model.model)
        return 6;
    EmptyWorld empty;
    rgn::WorkBudget movementWork(100);
    const auto candidate =
        rgn::prepareMovement(*model.model,
                             {{{0, 0, 0}, {}, {}, 0}, {{1, 0, 0}, {}, {}, 0}, {1}, 1},
                             empty,
                             {0, 1e-8, 1e-8},
                             movementWork,
                             *std::pmr::new_delete_resource());
    if (candidate.status != rgn::MovementStatus::ready || !candidate.candidate)
        return 7;
    // Public linkage only: proposing a command is not physical application.
    rgn::MovementExecution execution(model.model,
                                     *candidate.candidate,
                                     empty,
                                     {1e-8, 1e-8, 1e-8, .1, 0},
                                     {13, 1},
                                     movementWork,
                                     *std::pmr::new_delete_resource());
    const auto command = execution.propose(
        {{1}, empty.revision(), 1, 0, candidate.candidate->request().initial, {}}, .1);
    if (!command.command || command.command->kind() != rgn::MovementCommandKind::begin
        || command.update.report.phase != rgn::ExecutionPhase::awaitingReceipt)
        return 10;
    MeshSampler sampler;
    const std::array<double, 1> durations{1};
    const std::array<rgn::MovementChoice, 1> options{{{model.model, 10, durations}}};
    auto nodes = rgn::buildGroundMovementSource(*ground.mesh,
                                                sampler,
                                                options,
                                                {1},
                                                {5, 0},
                                                {100, 1 << 16},
                                                {11, 1},
                                                groundWork,
                                                *std::pmr::new_delete_resource());
    if (nodes.status != rgn::SearchSourceStatus::ready || !nodes.source)
        return 8;
    rgn::MovementSearchSpace physical(*nodes.source, empty, {0}, {0, 1e-8, 1e-8}, {12, 1});
    auto composed = registry.create(rgn::searchAlgorithms::aStar,
                                    physical,
                                    {0},
                                    groundWork,
                                    {1, 1, 4096},
                                    *std::pmr::new_delete_resource());
    if (!composed.query || composed.query->advance(1).status != rgn::SearchStatus::found)
        return 9;
    FreeVolume geometry;
    rgn::SparseVolumeBuilder volumes;
    rgn::WorkBudget volumeWork(32);
    auto volume = volumes.build(geometry,
                                {*bounds, {}, {19, 1}},
                                rgn::VolumeSettings(4),
                                {0, 0, 1},
                                volumeWork,
                                *std::pmr::new_delete_resource());
    rgn::WorkContext volumeContext{volumeWork, *std::pmr::new_delete_resource()};
    if (volume.status != rgn::VolumeStatus::ready || !volume.volume
        || volume.volume->locate({}, volumeContext).cell->region != rgn::VolumeRegion::free)
        return 11;
    rgn::VolumeSearchSpace geometric(*volume.volume, {-.5, 0, 0}, {.5, 0, 0}, 0, {20, 1});
    auto volumeRoute = registry.create(rgn::searchAlgorithms::aStar,
                                       geometric,
                                       geometric.initialState(),
                                       volumeWork,
                                       {4, 4, 4096},
                                       *std::pmr::new_delete_resource());
    if (!volumeRoute.query || volumeRoute.query->advance(4).status != rgn::SearchStatus::found
        || volumeRoute.query->report().cost != 1)
        return 12;
    auto airborneBuilder = controlled;
    const auto flight =
        airborneBuilder
            .contacts(rgn::MovementContact::endpointSupport, rgn::EndpointSupport::forbidden)
            .controlAcceleration(20)
            .build({21, 1});
    if (!flight.model)
        return 13;
    const auto airborne =
        rgn::prepareMovement(*flight.model,
                             {{{0, 0, 0}, {}, {}, 0}, {{1, 1, 1}, {}, {}, 0}, {1}, 2},
                             empty,
                             {0, 1e-8, 1e-8},
                             movementWork,
                             *std::pmr::new_delete_resource());
    if (airborne.status != rgn::MovementStatus::ready || !airborne.candidate)
        return 14;
    const std::array<rgn::VolumeMovementVariant, 1> flyingStates{{{{}, 0}}};
    const std::array<double, 1> flyingDurations{2};
    const std::array<rgn::MovementChoice, 1> flyingChoices{{{flight.model, 10, flyingDurations}}};
    rgn::WorkBudget flyingWork(1000);
    auto possibilities = rgn::buildVolumeMovementSource(*volume.volume,
                                                        {{-.5, 0, 0}, {}, {}, 0},
                                                        {{.5, 0, 0}, {}, {}, 0},
                                                        flyingStates,
                                                        flyingChoices,
                                                        {1},
                                                        {4096, 4096, 16},
                                                        {22, 1},
                                                        flyingWork,
                                                        *std::pmr::new_delete_resource());
    if (possibilities.status != rgn::SearchSourceStatus::ready || !possibilities.source)
        return 15;
    rgn::MovementSearchSpace flyingSpace(
        *possibilities.source, empty, possibilities.goalState, {4096, 1e-8, 1e-8}, {23, 1});
    auto flyingRoute = registry.create(rgn::searchAlgorithms::aStar,
                                       flyingSpace,
                                       possibilities.initialState,
                                       flyingWork,
                                       {16, 16, 16384},
                                       *std::pmr::new_delete_resource());
    if (!flyingRoute.query || flyingRoute.query->advance(8).status != rgn::SearchStatus::found)
        return 16;
    const std::array<rgn::MovementPhase, 2> phases{
        {{model.model, rgn::MovementEndpointQuery{0}, 1}, {model.model, {}, 1}}};
    EndpointFixture endpoints;
    auto sequence = rgn::MovementSequenceBuilder()
                        .phases(phases)
                        .checks({4096, 1e-8, 1e-8})
                        .limits({2, 4096, 4096})
                        .prepare({{{-.5, 0, 0}, {}, {}, 0}, {{.5, 0, 0}, {}, {}, 0}, {1}},
                                 empty,
                                 &endpoints,
                                 {25, 1},
                                 flyingWork,
                                 *std::pmr::new_delete_resource());
    if (sequence.status != rgn::MovementStatus::ready || !sequence.sequence
        || sequence.sequence->phases().size() != 2 || sequence.sequence->duration() != 2)
        return 17;
    rgn::MovementExecution sequenceExecution(std::move(sequence.sequence),
                                             empty,
                                             &endpoints,
                                             {1e-8, 1e-8, 1e-8, .25, 4096},
                                             {4096, 1e-8, 1e-8},
                                             {26, 1},
                                             flyingWork,
                                             *std::pmr::new_delete_resource());
    const auto admitted =
        sequenceExecution.propose({{1}, empty.revision(), 1, 0, {{-.5, 0, 0}, {}, {}, 0}, {}}, .25);
    if (!admitted.command || admitted.command->kind() != rgn::MovementCommandKind::begin
        || admitted.command->final())
        return 18;
    rgn::NavigationSettings navigationOptions{std::string(rgn::searchAlgorithms::dijkstra),
                                              {16, 16, 8192},
                                              {4096, 1e-8, 1e-8},
                                              {16, 8192, 8192},
                                              {1e-8, 1e-8, 1e-8, .25, 4096},
                                              2048,
                                              rgn::NavigationIncrementalResources{0, 0}};
    auto configuration = rgn::NavigationConfigurationBuilder()
                             .common(navigationOptions, {27, 1})
                             .requestPolicy({})
                             .resolve({28, 1}, 128);
    if (!configuration.configuration || !configuration.configuration->values().incremental
        || configuration.configuration->values().incremental->maximumScratchBytes != 0
        || configuration.configuration->values().incremental->maximumChangedStates != 0
        || configuration.configuration->origins().incremental != rgn::ConfigurationOrigin::common)
        return 19;
    rgn::WorkBudget compositionWork(10000);
    auto navigation = rgn::NavigationBuilder()
                          .body({1}, empty)
                          .configuration(*configuration.configuration)
                          .search(registry)
                          .movements(flyingChoices)
                          .volume(*volume.volume, flyingStates, {4096, 4096, 16})
                          .build({{-.5, 0, 0}, {}, {}, 0},
                                 {{.5, 0, 0}, {}, {}, 0},
                                 {29, 1},
                                 compositionWork,
                                 *std::pmr::new_delete_resource());
    if (!navigation.plan || navigation.plan->advance(16).phase != rgn::NavigationPhase::ready)
        return 20;
    auto authority = navigation.plan->execution({30, 1});
    if (!authority)
        return 21;
    const std::array<rgn::MovementCatalogueInput, 0> noEntries{};
    auto catalogue = rgn::MovementCatalogueBuilder().entries(noEntries).build(
        {31, 1}, {0, 0, 0, 4096}, compositionWork, *std::pmr::new_delete_resource());
    if (!catalogue.catalogue || !catalogue.catalogue->entries().empty())
        return 22;
    const std::array<rgn::MovementCatalogueInput, 1> declared{
        {{"sdk.profile", {32, 1}, *controlled.description(), {10, durations}}}};
    rgn::WorkBudget profileWork(10000);
    auto available = rgn::MovementCatalogueBuilder().entries(declared).build(
        {33, 1}, {1, 128, 4, 8192}, profileWork, *std::pmr::new_delete_resource());
    if (!available.catalogue)
        return 23;
    const std::array<std::string_view, 1> selected{"sdk.profile"};
    auto profiled =
        rgn::NavigationConfigurationBuilder()
            .common(navigationOptions, {34, 1})
            .requestPolicy({})
            .movements(*available.catalogue, selected, {35, 1})
            .movementRequestPolicy({})
            .resolve(
                {36, 1}, {128, {1, 128, 4, 8192}}, profileWork, *std::pmr::new_delete_resource());
    if (!profiled.configuration || !profiled.configuration->hasMovements())
        return 24;
    auto profilePlan = rgn::NavigationBuilder()
                           .body({1}, empty)
                           .configuration(*profiled.configuration)
                           .search(registry)
                           .volume(*volume.volume, flyingStates, {4096, 4096, 16})
                           .build({{-.5, 0, 0}, {}, {}, 0},
                                  {{.5, 0, 0}, {}, {}, 0},
                                  {37, 1},
                                  profileWork,
                                  *std::pmr::new_delete_resource());
    if (!profilePlan.plan || profilePlan.plan->advance(16).phase != rgn::NavigationPhase::ready)
        return 25;
    rgn::WorkBudget changeWork(1000);
    const std::array<rgn::SearchState, 3> changed{{{2}, {0}, {2}}};
    auto changes = rgn::SearchChangeSetBuilder().states(changed).build(
        {38, 1}, {38, 2}, {3, 4096}, changeWork, *std::pmr::new_delete_resource());
    if (!changes.changes || changes.changes->states().size() != 2
        || changes.changes->states().front() != rgn::SearchState{0})
        return 26;
    rgn::IncrementalSearchRegistry incremental;
    auto graphV1 = std::make_shared<PackageGraph>(rgn::SourceRevision{50, 1}, 1);
    auto graphV2 = std::make_shared<PackageGraph>(rgn::SourceRevision{50, 2}, 3);
    rgn::WorkBudget initialWork(10000), repairWork(10000), batchWork(1000);
    auto session = incremental.create(rgn::searchAlgorithms::lpaStar,
                                      graphV1,
                                      {{0}, {1}, {51, 1}},
                                      {16, 16, 16384, 8192, 16},
                                      initialWork,
                                      *std::pmr::new_delete_resource());
    if (!session.session || session.session->advance(16).search.cost != 1
        || session.session->report().search.status != rgn::SearchStatus::found)
        return 27;
    const std::array<rgn::SearchState, 2> dirty{{{0}, {1}}};
    auto batch =
        rgn::SearchChangeSetBuilder().states(dirty).build(graphV1->revision(),
                                                          graphV2->revision(),
                                                          {2, 4096},
                                                          batchWork,
                                                          *std::pmr::new_delete_resource());
    if (!batch.changes
        || !session.session->update(graphV2, *batch.changes, {{0}, {1}, {51, 2}}, repairWork)
                .accepted())
        return 28;
    const auto repaired = session.session->advance(16);
    std::array<rgn::SearchPathStep, 2> repairedPath{};
    if (repaired.search.status != rgn::SearchStatus::found || repaired.search.cost != 3
        || session.session->copyPath(repairedPath) != rgn::SearchCopyStatus::copied
        || repairedPath.back().cost != 3)
        return 29;
    rgn::WorkBudget physicalGraphWork(10000);
    auto physicalProposals = rgn::buildVolumeMovementSource(*volume.volume,
                                                            {{-.5, 0, 0}, {}, {}, 0},
                                                            {{.5, 0, 0}, {}, {}, 0},
                                                            flyingStates,
                                                            flyingChoices,
                                                            {1},
                                                            {4096, 4096, 16},
                                                            {52, 1},
                                                            physicalGraphWork,
                                                            *std::pmr::new_delete_resource());
    if (!physicalProposals.source)
        return 30;
    std::shared_ptr<rgn::MovementSource> physicalSource = std::move(physicalProposals.source);
    rgn::MovementSearchGraph physicalGraph(
        physicalSource, std::make_shared<EmptyWorld>(), {4096, 1e-8, 1e-8}, {53, 1});
    rgn::WorkContext physicalContext{physicalGraphWork, *std::pmr::new_delete_resource()};
    struct CountArcs final : rgn::SearchArcSink {
        std::size_t count{};
        rgn::SearchAction action{};
        bool offer(const rgn::SearchArc& arc) override {
            ++count;
            action = arc.action;
            return true;
        }
    } incoming;
    if (!physicalGraph.presence({0}, physicalContext).present
        || physicalGraph.arcs({1}, rgn::SearchAdjacency::incoming, incoming, physicalContext)
               != rgn::SearchSourceStatus::ready
        || !incoming.count || !physicalGraph.describe(incoming.action, physicalContext).transition)
        return 31;
    rgn::WorkBudget sessionSetup(1000), sessionWork(10000), executionWork(64);
    auto sessionVolume = volumes.build(geometry,
                                       {*bounds, {}, {54, 1}},
                                       rgn::VolumeSettings(4),
                                       {0, 0, 1},
                                       sessionSetup,
                                       *std::pmr::new_delete_resource());
    if (!sessionVolume.volume)
        return 32;
    std::shared_ptr<const rgn::Volume> retainedVolume = std::move(sessionVolume.volume);
    auto sessionValues = navigationOptions;
    sessionValues.strategy = rgn::searchAlgorithms::dStar;
    sessionValues.incremental = rgn::NavigationIncrementalResources{8192, 16};
    auto sessionConfig = rgn::NavigationConfigurationBuilder()
                             .common(sessionValues, {55, 1})
                             .requestPolicy({})
                             .resolve({56, 1}, 128);
    if (!sessionConfig.configuration)
        return 33;
    auto currentWorld = std::make_shared<EmptyWorld>();
    auto navigationSession = rgn::NavigationBuilder()
                                 .body({1}, currentWorld)
                                 .planning(std::make_shared<EmptyWorld>())
                                 .configuration(*sessionConfig.configuration)
                                 .search(incremental)
                                 .movements(flyingChoices)
                                 .volume(retainedVolume, flyingStates, {4096, 4096, 16})
                                 .buildSession({{-.5, 0, 0}, {}, {}, 0},
                                               {{.5, 0, 0}, {}, {}, 0},
                                               {{57, 1}, {58, 1}, {59, 1}},
                                               sessionWork,
                                               *std::pmr::new_delete_resource());
    if (!navigationSession.session)
        return 34;
    for (unsigned slice = 0;
         slice < 32
         && navigationSession.session->report().phase == rgn::NavigationSessionPhase::planning;
         ++slice)
        navigationSession.session->advance(8);
    if (navigationSession.session->report().phase != rgn::NavigationSessionPhase::ready
        || !navigationSession.session->prepared())
        return 35;
    if (navigationSession.session->admit({60, 1}, executionWork).status
        != rgn::NavigationAdmissionStatus::ready)
        return 36;
    if (!navigationSession.session->requestInterruption()
        || navigationSession.session->execution()->phase != rgn::ExecutionPhase::interrupted)
        return 37;
    AdditiveFixture additive;
    rgn::WorkBudget additiveWork(128);
    auto exact = registry.create(rgn::searchAlgorithms::dijkstra,
                                 additive,
                                 {0},
                                 additiveWork,
                                 {8, 8, 8192},
                                 *std::pmr::new_delete_resource());
    if (!exact.query || exact.query->advance(16).cost != std::nextafter(1., 2.))
        return 38;
    auto dstarGraph = std::make_shared<PackageGraph>(rgn::SourceRevision{62, 1}, 2.);
    rgn::WorkBudget dstarInitial(1000), dstarMove(1000);
    auto dstar = incremental.create(rgn::searchAlgorithms::dStarLite,
                                    dstarGraph,
                                    {{0}, {1}, {63, 1}},
                                    {8, 8, 8192, 8192, 8},
                                    dstarInitial,
                                    *std::pmr::new_delete_resource());
    if (!dstar.session || dstar.session->advance(16).search.cost != 2)
        return 39;
    if (!dstar.session->reanchor({{1}, {1}, {63, 2}}, dstarMove).accepted()
        || dstar.session->advance(16).search.pathSize != 1)
        return 40;
    rgn::WorkBudget highLevelMove(10000);
    if (!navigationSession.session->reanchor({1}, {59, 2}, highLevelMove).accepted())
        return 41;
    for (unsigned slice = 0;
         slice < 32
         && navigationSession.session->report().phase == rgn::NavigationSessionPhase::planning;
         ++slice)
        navigationSession.session->advance(8);
    if (navigationSession.session->report().phase != rgn::NavigationSessionPhase::ready
        || navigationSession.session->report().initial != rgn::SearchState{1})
        return 42;
    navigationSession.session->cancel();
    auto steeringValues = navigationOptions;
    steeringValues.steering = rgn::SteeringSettings{2, 4, 0, 2, 4, 0};
    steeringValues.steering->range = rgn::SteeringRangeSettings{.5, 1, 1.5, 2};
    steeringValues.steering->facing = rgn::SteeringFacingSettings{1, 2, 4};
    const auto steeringParameters = *steeringValues.steering;
    steeringValues.steering.reset();
    rgn::WorkBudget steeringSetup{10000};
    auto steeringInput =
        rgn::NavigationConfigurationBuilder()
            .common(steeringValues, {64, 1})
            .requestPolicy({})
            .capture({128, 0, 0, 0, 0, 65536}, steeringSetup, *std::pmr::new_delete_resource());
    if (!steeringInput.input)
        return 43;
    rgn::NavigationProfileBuilder steeringProfile(*steeringInput.input,
                                                  {64, 2},
                                                  {65, 1},
                                                  {0, 0, 65536},
                                                  steeringSetup,
                                                  *std::pmr::new_delete_resource());
    auto configuredSteering =
        steeringProfile.steering(steeringParameters)
            .end()
            .build({128, {0, 0, 0, 0}, 0, 0}, steeringSetup, *std::pmr::new_delete_resource());
    if (!configuredSteering.profile)
        return 43;
    auto steeringConfig = std::move(configuredSteering.profile->configuration);
    rgn::SteeringRegistry steering;
    rgn::WorkBudget steeringWork(16);
    const std::array<rgn::SteeringTerm, 1> terms{{{rgn::steeringAlgorithms::seek, {10, 0, 0}, 1}}};
    const auto preference = rgn::NavigationBuilder()
                                .configuration(steeringConfig)
                                .steer(steering,
                                       terms,
                                       {{}, {}, {}, 0},
                                       .25,
                                       steeringWork,
                                       *std::pmr::new_delete_resource());
    if (preference.status != rgn::SteeringStatus::ready || preference.velocity != rgn::Vec3{1, 0, 0}
        || preference.configuration != rgn::SourceRevision{65, 1})
        return 44;
    const rgn::SteeringTargetMotion observedTarget{{.5, 0, 0}, {71, 1}, {72, 1}, 0, 1};
    const rgn::SteeringEpoch targetEpoch{{71, 1}, .25};
    const std::array<rgn::SteeringTerm, 1> kineticTerms{
        {{rgn::steeringAlgorithms::matchVelocity, {}, 1, &observedTarget}}};
    const auto matched = rgn::NavigationBuilder()
                             .configuration(steeringConfig)
                             .steer(steering,
                                    kineticTerms,
                                    {{}, {}, {}, 0},
                                    .25,
                                    steeringWork,
                                    *std::pmr::new_delete_resource(),
                                    targetEpoch);
    if (matched.status != rgn::SteeringStatus::ready || matched.velocity != rgn::Vec3{.5, 0, 0}
        || matched.epoch != targetEpoch || matched.configuration != rgn::SourceRevision{65, 1})
        return 101;
    const std::array<rgn::SteeringTerm, 1> relativeTerms{
        {{rgn::steeringAlgorithms::maintainRange, {2, 0, 0}, 1, &observedTarget}}};
    const auto relative = rgn::NavigationBuilder()
                              .configuration(steeringConfig)
                              .steer(steering,
                                     relativeTerms,
                                     {{}, {}, {}, 0},
                                     .5,
                                     steeringWork,
                                     *std::pmr::new_delete_resource(),
                                     targetEpoch);
    if (relative.status != rgn::SteeringStatus::ready
        || relative.velocity != rgn::Vec3{1.0625, 0, 0} || relative.epoch != targetEpoch)
        return 102;
    const rgn::SteeringFacingObservation facing{{0, 0, 1}, {}, targetEpoch};
    const rgn::SteeringComposition intent{
        {{2, 0, 0}, &observedTarget},
        rgn::steeringAlgorithms::maintainRange,
        {},
        {},
        rgn::SteeringFacingRequest{
            rgn::steeringAlgorithms::faceTarget, &facing, rgn::Vec3{0, 1, 0}}};
    const auto axes = rgn::NavigationBuilder()
                          .configuration(steeringConfig)
                          .composeSteering(steering,
                                           intent,
                                           {{}, {}, {}, 0},
                                           .5,
                                           steeringWork,
                                           *std::pmr::new_delete_resource(),
                                           targetEpoch);
    if (axes.status != rgn::SteeringStatus::ready || axes.velocity != relative.velocity
        || !axes.angularVelocity || axes.angularVelocity->y <= 0
        || axes.configuration != rgn::SourceRevision{65, 1})
        return 109;
    auto smoothingValues = navigationOptions;
    smoothingValues.smoothing = rgn::SmoothingSettings{
        std::string(rgn::smoothingAlgorithms::greedyShortcut), 4, 4, 1, 0, 8192, 8192};
    auto smoothingConfig = rgn::NavigationConfigurationBuilder()
                               .common(smoothingValues, {66, 1})
                               .requestPolicy({})
                               .resolve({67, 1}, 128);
    if (!smoothingConfig.configuration)
        return 45;
    const rgn::MovementState smoothInitial{{-.5, 0, 0}, {}, {}, 0},
        smoothTerminal{{.5, 0, 0}, {}, {}, 0};
    const std::array<rgn::MovementPhase, 2> smoothPhases{
        {{flight.model, {}, 1, rgn::MovementState{{}, {}, {}, 0}},
         {flight.model, {}, 1, smoothTerminal}}};
    rgn::WorkBudget smoothingWork(1000);
    auto smoothInput = rgn::MovementSequenceBuilder()
                           .phases(smoothPhases)
                           .checks(smoothingValues.checks)
                           .limits(smoothingValues.sequence)
                           .prepare({smoothInitial, smoothTerminal, {1}},
                                    empty,
                                    nullptr,
                                    {68, 1},
                                    smoothingWork,
                                    *std::pmr::new_delete_resource());
    if (!smoothInput.sequence)
        return 46;
    const std::array<std::shared_ptr<const rgn::MovementModel>, 1> smoothAllowed{flight.model};
    rgn::SmoothingRegistry smoothingRegistry;
    const auto smoothed =
        rgn::NavigationBuilder()
            .body({1}, empty)
            .configuration(*smoothingConfig.configuration)
            .smooth(smoothingRegistry,
                    *smoothInput.sequence,
                    {{69, 1}, smoothAllowed, {}, smoothInput.sequence->revision()},
                    nullptr,
                    {70, 1},
                    smoothingWork,
                    *std::pmr::new_delete_resource());
    if (!smoothed.sequence || !smoothed.report.changed || smoothed.sequence->phases().size() != 1
        || smoothed.report.configuration != rgn::SourceRevision{67, 1})
        return 47;
    rgn::WorkBudget ownerPlanWork(10000), ownerSmoothWork(10000), ownerSessionWork(10000);
    auto ownerPlan = rgn::NavigationBuilder()
                         .body({1}, empty)
                         .configuration(*smoothingConfig.configuration)
                         .search(registry)
                         .movements(flyingChoices)
                         .volume(*retainedVolume, flyingStates, {4096, 4096, 16})
                         .build(smoothInitial,
                                smoothTerminal,
                                {73, 1},
                                ownerPlanWork,
                                *std::pmr::new_delete_resource());
    if (!ownerPlan.plan || ownerPlan.plan->advance(32).phase != rgn::NavigationPhase::ready
        || !ownerPlan.plan->prepared())
        return 48;
    const auto transformed =
        ownerPlan.plan->smooth(smoothingRegistry,
                               {{74, 1}, smoothAllowed, {}, ownerPlan.plan->prepared()->revision()},
                               {75, 1},
                               ownerSmoothWork);
    std::optional<rgn::MovementExecution> ownerExecution;
    if (!transformed.accepted() || transformed.problem.issue != rgn::NavigationIssue::none
        || !ownerPlan.plan->report().smoothing
        || ownerPlan.plan->prepared()->revision() != rgn::SourceRevision{75, 1}
        || !ownerPlan.plan->execution(ownerExecution, {76, 1}) || !ownerExecution
        || ownerPlan.plan->execution(ownerExecution, {76, 2}))
        return 49;
    auto ownerValues = smoothingValues;
    ownerValues.strategy = rgn::searchAlgorithms::lpaStar;
    ownerValues.incremental = rgn::NavigationIncrementalResources{8192, 16};
    auto ownerConfig = rgn::NavigationConfigurationBuilder()
                           .common(ownerValues, {77, 1})
                           .requestPolicy({})
                           .resolve({78, 1}, 128);
    if (!ownerConfig.configuration)
        return 50;
    auto ownerSession = rgn::NavigationBuilder()
                            .body({1}, currentWorld)
                            .planning(std::make_shared<EmptyWorld>())
                            .configuration(*ownerConfig.configuration)
                            .search(incremental)
                            .movements(flyingChoices)
                            .volume(retainedVolume, flyingStates, {4096, 4096, 16})
                            .buildSession(smoothInitial,
                                          smoothTerminal,
                                          {{79, 1}, {80, 1}, {81, 1}},
                                          ownerSessionWork,
                                          *std::pmr::new_delete_resource());
    if (!ownerSession.session
        || ownerSession.session->advance(32).phase != rgn::NavigationSessionPhase::ready)
        return 51;
    const auto transformedSession = ownerSession.session->smooth(
        smoothingRegistry,
        {{82, 1}, smoothAllowed, {}, ownerSession.session->prepared()->revision()},
        {83, 1},
        ownerSmoothWork);
    if (!transformedSession.accepted()
        || transformedSession.problem.issue != rgn::NavigationIssue::none
        || !ownerSession.session->report().smoothing
        || ownerSession.session->admit({84, 1}, executionWork).status
               != rgn::NavigationAdmissionStatus::ready)
        return 52;
    rgn::WorkBudget followingWork(10000);
    const std::array<double, 2> followingWeights{1, 0};
    const rgn::PathFollowingSettings followingSettings{
        std::string(rgn::steeringAlgorithms::seek), .25, 100, 4, 1, 0, 2, 128, 65536};
    auto following =
        rgn::PathFollowingBuilder()
            .steering(std::make_shared<rgn::SteeringRegistry>(), {1, 4, 0, 1, 1, 65536})
            .settings(followingSettings)
            .permissions({{87, 1}, smoothInput.sequence->revision(), smoothAllowed, {}})
            .weights(followingWeights)
            .checks(smoothingValues.checks)
            .build(*smoothInput.sequence,
                   empty,
                   {88, 1},
                   65536,
                   followingWork,
                   *std::pmr::new_delete_resource());
    if (following.status != rgn::MovementStatus::ready || !following.policy)
        return 54;
    rgn::WorkContext followingContext{followingWork, *std::pmr::new_delete_resource()};
    const auto followed = following.policy->evaluate(
        {*smoothInput.sequence, {{1}, empty.revision(), 1, 0, smoothInitial, {}}, 0, true},
        followingContext);
    if (followed.target.endpoint.status != rgn::MovementStatus::ready
        || !followed.statistics.selectedWeight
        || followed.target.endpoint.state->velocity == rgn::Vec3{}
        || following.policy->permissionsRevision() != rgn::SourceRevision{87, 1})
        return 55;
    rgn::WorkBudget policyWork(1000);
    rgn::MovementExecution policyExecution(std::move(smoothInput.sequence),
                                           empty,
                                           nullptr,
                                           smoothingValues.execution,
                                           smoothingValues.checks,
                                           {86, 1},
                                           policyWork,
                                           *std::pmr::new_delete_resource(),
                                           std::make_shared<PackagePhasePolicy>());
    const auto policyCommand =
        policyExecution.propose({{1}, empty.revision(), 1, 0, smoothInitial, {}}, .125);
    if (!policyCommand.command || !policyExecution.report().policy
        || policyExecution.report().policy->revision != rgn::SourceRevision{85, 1}
        || policyExecution.report().policy->status != rgn::MovementStatus::ready)
        return 53;
    auto followedValues = smoothingValues;
    followedValues.steering = rgn::SteeringSettings{1, 4, 0, 1, 1, 65536};
    followedValues.following =
        rgn::NavigationFollowingSettings{followingSettings, followingWeights, 65536};
    auto followedConfig = rgn::NavigationConfigurationBuilder()
                              .common(followedValues, {89, 1})
                              .requestPolicy({})
                              .resolve({90, 1},
                                       {128, {0, 0, 0, 0}, 2, 65536},
                                       followingWork,
                                       *std::pmr::new_delete_resource());
    if (!followedConfig.configuration)
        return 56;
    auto followedPlan = rgn::NavigationBuilder()
                            .body({1}, empty)
                            .configuration(*followedConfig.configuration)
                            .search(registry)
                            .movements(flyingChoices)
                            .volume(*retainedVolume, flyingStates, {4096, 4096, 16})
                            .build(smoothInitial,
                                   smoothTerminal,
                                   {91, 1},
                                   followingWork,
                                   *std::pmr::new_delete_resource());
    if (!followedPlan.plan || followedPlan.plan->advance(32).phase != rgn::NavigationPhase::ready)
        return 57;
    std::optional<rgn::MovementExecution> followedOwner;
    const auto followingAdmission = followedPlan.plan->follow(
        followedOwner,
        {92, 1},
        {std::make_shared<rgn::SteeringRegistry>(),
         {{93, 1}, followedPlan.plan->prepared()->revision(), smoothAllowed, {}},
         {94, 1}},
        followingWork);
    if (!followingAdmission.committed
        || followingAdmission.status != rgn::NavigationAdmissionStatus::ready || !followedOwner
        || followingAdmission.following->configuration != rgn::SourceRevision{90, 1})
        return 58;
    const auto commanded =
        followedOwner->propose({{1}, empty.revision(), 1, 0, smoothInitial, {}}, .125);
    if (!commanded.command
        || followedOwner->report().policy->revision != rgn::SourceRevision{94, 1})
        return 59;
    if (followedOwner->engagement())
        return 107; // A proposed begin has no applied receipt.
    const auto neighborRegion = *rgn::Aabb::fromCorners({-1, -1, -1}, {1, 1, 1});
    const std::array<rgn::NeighborObservation, 1> neighborInputs{
        {{{{1}, {301, 1}, 1, 0, {{}, {}, {}, 0}, {}},
          neighborRegion,
          rgn::NeighborKnowledge::linearVelocity,
          {}}}};
    rgn::WorkBudget neighborWork(4096);
    const rgn::NeighborDescription neighborDescription{{302, 1}, {303, 1}, 0, 1, neighborRegion};
    const auto neighborBuild =
        rgn::NeighborPopulationBuilder()
            .observations(neighborInputs)
            .build(
                neighborDescription, {1, 1, 65536}, neighborWork, *std::pmr::new_delete_resource());
    if (!neighborBuild.source)
        return 103;
    std::array<std::size_t, 1> neighborOutput{};
    const auto neighborQuery = neighborBuild.source->query(
        {{302, 1}, {303, 1}, 0, neighborRegion, {}}, neighborOutput, neighborWork);
    if (neighborQuery.status != rgn::NeighborStatus::ready || neighborQuery.count != 1
        || neighborOutput[0] != 0)
        return 104;
    const auto bounded = rgn::AvoidancePopulation::prepare(
        neighborBuild.source, {1, 1, 2, .1, {0, 1, 0}, 0, 1e-5, 1e-9}, neighborWork);
    if (bounded.status != rgn::NeighborStatus::ready || !bounded.population)
        return 105;
    const rgn::AvoidancePhaseInput avoidance{*bounded.population, neighborOutput[0]};
    if (avoidance.population.source() != neighborBuild.source.get() || avoidance.selfIndex != 0)
        return 106;
    rgn::WorkContext coordinationWork{neighborWork, *std::pmr::new_delete_resource()};
    if (rgn::verifyCoordinatedPhases(*bounded.population, {}, {2, 2, 65536, 8}, coordinationWork)
            .status
        != rgn::MovementStatus::invalidInput)
        return 108;
    if (rgn::verifyCoordinatedContinuations(
            *bounded.population, {}, {2, 2, 65536, 8}, coordinationWork)
            .status
        != rgn::MovementStatus::invalidInput)
        return 109;
    rgn::CoordinationPermitRegistration permit(301);
    if (permit.state() != rgn::CoordinationPermitState::idle
        || permit.revoke({301, 1}) != rgn::MovementStatus::stale || permit.protectedUntil())
        return 110;
    if (rgn::verifyCoordinatedTraces(*bounded.population, {}, {2, 2, 65536, 8}, coordinationWork)
            .status
        != rgn::MovementStatus::invalidInput)
        return 111;
    const auto rotation = rgn::RigidRotation::fromQuaternion(2, {0, 1, 0});
    if (!rotation || rotation->rotate({1, 0, 0}) != rgn::Vec3{.6, 0, -.8})
        return 112;
    return std::puts(rgn::version::text) < 0 ? 1 : 0;
}
