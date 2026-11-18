// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "regional_journey.h"
#include "detail/regional_scene.h"
#include "frame_clock.h"
#include "simulation/movement_descriptions.h"
#include <rgn/navigation/regional_route.h>
#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace rgn::studio {
namespace {
using Status = SearchSourceStatus;
using namespace simulation;
constexpr MovementBody body{1};
constexpr std::size_t flightStyle = 3; // Existing Volume entry in the viewport palette.
constexpr std::uint64_t windowIdentity = 20, permitIdentity = 21, firstOwnerIdentity = 22;
enum class Node : std::uint64_t {
    spawn,
    frontier,
    destination,
    alternate
};
constexpr SearchState stateId(Node node) noexcept {
    return {static_cast<std::uint64_t>(node)};
}
constexpr std::size_t nodeCount = 4;

using AnchorSource = navigation_detail::RegionalAnchorSource;

class RecoveryRoute final : public RegionalRouteTopology, public RegionalMovementProvider {
public:
    RecoveryRoute(const PreviewDefinition& scene,
                  const RegionalRecoverySettings& demo,
                  std::shared_ptr<const MovementModel> model,
                  double duration)
        : anchors_{{{scene.spawn, demo.departureVelocity, {}, 0},
                    {demo.frontier, demo.departureVelocity, {}, 0},
                    {scene.goal, {}, {}, 0},
                    {demo.alternate, {}, {}, 0}}},
          bounds_(scene.localBounds), model_(std::move(model)), duration_(duration) {}
    const MovementState& anchor(Node node) const noexcept {
        return anchors_[stateId(node).value];
    }
    void closeDirect(bool awaitDetail) noexcept {
        alternateAvailable_ = !awaitDetail;
        ++revision_.revision;
    }
    Status restoreAlternate(SourceRevision missing) noexcept {
        if (missing != revision_ || alternateAvailable_)
            return Status::stale;
        ++revision_.revision;
        alternateAvailable_ = true;
        return Status::ready;
    }
    SourceRevision revision() const noexcept override {
        return revision_;
    }
    Status exhaustionStatus() const noexcept override {
        return alternateAvailable_ ? Status::ready : Status::missingData;
    }
    SearchEvaluation evaluate(SearchState state, WorkContext&) override {
        return {state.value < anchors_.size() ? Status::ready : Status::invalid,
                state == stateId(Node::destination),
                0};
    }
    Status expand(SearchState from, SearchTransitionSink& sink, WorkContext&) override {
        for (const auto& arc : arcs)
            if (stateId(arc.from) == from && available(arc)
                && !sink.offer({stateId(arc.to), arc.action, duration_, 0}))
                break;
        return Status::ready;
    }
    RegionalRouteAnchor anchor(SearchState state, WorkContext&) override {
        return state.value < anchors_.size()
                   ? RegionalRouteAnchor{Status::ready, RegionalMovementAnchor{region(state), {0}}}
                   : RegionalRouteAnchor{Status::invalid, {}};
    }
    RegionalRouteLink
    link(SearchState from, SearchState to, SearchAction action, WorkContext&) override {
        for (const auto& arc : arcs)
            if (stateId(arc.from) == from && stateId(arc.to) == to && arc.action == action
                && available(arc))
                return {Status::ready, RegionalMovementPort{{0}, {0}, model_, duration_}};
        return {Status::invalid, {}};
    }
    RegionalMovementLoad
    load(SourceRevision requested, WorkBudget& work, std::pmr::memory_resource& memory) override {
        if (!work.consume(1))
            return {Status::workLimit, {}};
        if (!alternateAvailable_ && requested == region(stateId(Node::alternate)))
            return {Status::missingData, {}};
        for (std::size_t index = 0; index < anchors_.size(); ++index)
            if (requested == region({index}))
                return {
                    Status::ready,
                    LoadedMovementRegion{std::allocate_shared<AnchorSource>(
                                             std::pmr::polymorphic_allocator<AnchorSource>(&memory),
                                             requested,
                                             anchors_[index]),
                                         bounds_}};
        return {Status::missingData, {}};
    }

private:
    struct Arc {
        Node from, to;
        SearchAction action;
    };
    static constexpr SearchAction direct{2};
    static constexpr std::array arcs{Arc{Node::spawn, Node::frontier, {1}},
                                     Arc{Node::frontier, Node::destination, direct},
                                     Arc{Node::frontier, Node::alternate, {3}},
                                     Arc{Node::alternate, Node::destination, {4}}};
    static SourceRevision region(SearchState state) noexcept {
        return {30 + state.value, 1};
    }
    bool available(const Arc& arc) const noexcept {
        if (arc.action == direct)
            return revision_.revision == 1;
        return alternateAvailable_ || (arc.from != Node::alternate && arc.to != Node::alternate);
    }
    std::array<MovementState, nodeCount> anchors_;
    Aabb bounds_;
    std::shared_ptr<const MovementModel> model_;
    double duration_;
    SourceRevision revision_{40, 1};
    bool alternateAvailable_{true};
};

struct WindowCoverage final : ForceRegionalCoverage {
    std::array<SourceRevision, 2> windows{};
    bool current(SourceRevision revision) const noexcept override {
        return revision.identity && (windows.front() == revision || windows.back() == revision);
    }
};

JourneySettings configureJourney(const RegionalRecoverySettings& demo) {
    auto settings = defaultVolumeJourneySettings();
    settings.smoothing.enabled = false;
    settings.following.enabled = false;
    settings.resumeAfterDeviation = true;
    settings.physicalStep = demo.physicalStep;
    settings.execution.maximumStep = demo.physicalStep;
    if (demo.navigationWork)
        settings.navigationWork = *demo.navigationWork;
    return settings;
}
}

struct RegionalJourney::Attempt {
    Attempt(const PreviewScene& scene,
            RegionalRecoverySettings demo,
            double impulse,
            std::pmr::memory_resource& memory,
            RegionalRecoveryMode mode)
        : demo(demo), impulse(impulse), mode(mode), memory(memory),
          settings(configureJourney(demo)),
          configuration(navigation_detail::regionalConfiguration(settings, scene.revision())),
          world(makeSceneWorld(scene, settings, body, true)),
          model(MovementBuilder(settings.volume->movement).build({41, 1}).model),
          route(scene.definition(), demo, model, settings.volume->duration),
          host(world,
               world,
               body,
               route.anchor(Node::spawn),
               settings.physics,
               nullptr,
               nullptr,
               nullptr,
               {},
               nullptr,
               ForceRegionalSettings{coverage,
                                     permitIdentity,
                                     demo.maximumBrakeDuration,
                                     settings.execution.positionTolerance,
                                     settings.execution.velocityTolerance}),
          navigation(settings.navigationWork), physics(settings.physicalWork),
          physical{physics, memory},
          repair(route, world, body, configuration, {42, 1}, {}, navigation) {
        const auto positive = [](double value) { return std::isfinite(value) && value > 0; };
        if (scene.definition().domain != SceneDomain::volume || scene.definition().origin != Vec3{}
            || !model || !positive(demo.physicalStep) || !positive(demo.maximumBrakeDuration)
            || !positive(demo.stopMarkerRadius) || !std::isfinite(impulse) || impulse == 0
            || std::abs(impulse) > settings.physics.maximumImpulseSpeed)
            throw std::invalid_argument("Invalid regional recovery scenario settings");
    }

    void fail(std::string_view message) noexcept {
        problem = message;
        recovery.phase = JourneyRecoveryPhase::refused;
        phase = JourneyPhase::failed;
    }
    void rememberGuide(const MovementSequence& sequence) {
        if (sequence.phases().size() > guide.size() - guideSize
            || guideSize + sequence.phases().size() + closed.size()
                   > settings.maximumPreviewBytes / sizeof(PredictionSegment))
            throw std::length_error("Regional guide display budget");
        for (const auto& phase : sequence.phases()) {
            const auto& request = phase.candidate.request();
            guide[guideSize++] = {request.initial.position, request.terminal.position, flightStyle};
        }
    }
    void plan() {
        const bool restart = recovery.stop.has_value();
        const auto start = stateId(restart ? Node::frontier : Node::spawn);
        const auto destination = stateId(Node::destination);
        const std::uint64_t episode = restart ? 2 : 1;
        const SourceRevision owner{firstOwnerIdentity + episode, 1};
        const SourceRevision firstWindow{windowIdentity, 2 * episode - 1},
            secondWindow{windowIdentity, 2 * episode};
        if (restart) {
            const auto refreshed = repair.refreshTopology(route.revision());
            if (refreshed != Status::ready) {
                navigationProblem = {refreshed == Status::workLimit ? NavigationIssue::workLimit
                                                                    : NavigationIssue::source,
                                     refreshed};
                fail("Revision regionale refusee");
                return;
            }
            navigationProblem = {};
        }
        SearchRegistry registry;
        const auto builder =
            NavigationBuilder().body(body, world).configuration(configuration).search(registry);
        auto query = registry.create(
            settings.strategy, repair, start, navigation, settings.searchLimits, memory);
        if (!query.query) {
            navigationProblem = {NavigationIssue::strategy, Status::ready, query.status};
            fail("Recherche regionale indisponible");
            return;
        }
        // The development graph has four nodes. Search and physical refinement
        // both run under the configured grant. Copy at most its three path nodes.
        search = query.query->advance(nodeCount);
        std::array<SearchPathStep, 3> path;
        if (search.status != SearchStatus::found || search.pathSize != path.size()
            || query.query->copyPath(path) != SearchCopyStatus::copied) {
            navigationProblem.issue = NavigationIssue::search;
            fail("Aucun itineraire regional complet");
            return;
        }
        if (path[1].state != stateId(restart ? Node::alternate : Node::frontier)
            || path.back().state != destination) {
            fail("Itineraire regional incompatible avec la scene");
            return;
        }
        query.query.reset();
        const auto departure = restart
                                   ? std::optional{RegionalStoppedDeparture{
                                         *execution,
                                         host.snapshot(),
                                         start,
                                         destination,
                                         NavigationStopConnector{model, settings.volume->duration}}}
                                   : std::nullopt;
        auto first = builder.refineRegional(
            repair,
            search,
            path,
            0,
            route,
            firstWindow,
            {demo.maximumLookupBytes, std::min(demo.maximumWindowBytes, demo.maximumJointBytes)},
            memory,
            departure ? &*departure : nullptr);
        if (!prepared(first))
            return;
        auto firstPlan = first.takePlan();
        guideSize = 0;
        rememberGuide(*firstPlan->prepared());
        firstGuideSize = guideSize;
        execution.reset(); // The old physical stop is already confirmed.
        if (!firstPlan->execution(execution, owner)) {
            fail("Admission du premier segment refusee");
            return;
        }
        const auto remaining = demo.maximumJointBytes - execution->regionalResidentBytes();
        auto second = builder.refineRegional(
            repair,
            search,
            path,
            1,
            route,
            secondWindow,
            {demo.maximumLookupBytes, std::min(demo.maximumWindowBytes, remaining)},
            memory);
        if (!prepared(second)) {
            execution.reset(); // The new grant has no physical effects yet.
            return;
        }
        auto secondPlan = second.takePlan();
        rememberGuide(*secondPlan->prepared());
        passage = {{permitIdentity, ++permitRevision},
                   owner,
                   firstWindow,
                   secondWindow,
                   secondPlan->prepared()->request().initial};
        if (secondPlan->stageRegional(*execution, passage.permit, demo.maximumJointBytes)
            != MovementStatus::ready) {
            execution.reset();
            fail("Residence de la fenetre suivante refusee");
            return;
        }
        inspection.peakResidentBytes =
            std::max(inspection.peakResidentBytes, execution->regionalResidentBytes());
        coverage.windows = {firstWindow, secondWindow};
        if (const auto offered = host.offerRegionalContinuation(passage, physical);
            offered.issue != ExecutionIssue::none) {
            execution.reset();
            executionProblem = offered;
            fail("Permis regional refuse");
            return;
        }
        inspection.alternateSelected = restart;
        frontierReady = false;
        phase = JourneyPhase::ready;
    }
    bool prepared(RegionalRouteRefinement& refinement) {
        const auto result = refinement.advance(nodeCount);
        if (result.phase == NavigationPhase::ready)
            return true;
        navigationProblem = result.problem;
        fail("Raffinement physique regional refuse");
        return false;
    }

    void closeDirect() {
        const auto observed = host.snapshot();
        const Vec3 delta{impulse, 0, 0};
        const auto velocity = observed.state.velocity + delta;
        if (!velocity.finite() || velocity == observed.state.velocity) {
            execution->requestInterruption();
            fail("Impulsion regionale non representable");
            phase = JourneyPhase::stopping;
            return;
        }
        host.impulse(delta);
        host.revokeRegionalContinuation(passage.permit);
        coverage.windows.back() = {};
        route.closeDirect(mode == RegionalRecoveryMode::awaitAvailability);
        if (route.exhaustionStatus() == Status::missingData) {
            inspection.missingDetail = route.revision();
            navigationProblem = {NavigationIssue::source, Status::missingData};
            executionProblem = {ExecutionIssue::movementFailure, MovementStatus::missingData};
            execution->requestInterruption();
            braking();
        }
        inspection.directClosed = true;
        closed.front() = {route.anchor(Node::frontier).position,
                          route.anchor(Node::destination).position,
                          flightStyle};
        // Hide the invalid successor immediately. The original prefix remains visible.
        guideSize = firstGuideSize;
    }
    void settle(const MovementCommand& command, const ExecutionReceipt& receipt) {
        inspection.lastReceipt = receipt.status;
        const auto update = execution->acknowledge(receipt);
        executionProblem = update.report.problem;
        if (update.event == ExecutionEvent::advanced && command.regionalContinuation()) {
            frontierReady = true;
            if (inspection.alternateSelected)
                inspection.alternateObserved = true;
            else
                closeDirect();
        }
        if (update.event == ExecutionEvent::began) {
            phase = JourneyPhase::executing;
            if (command.regionalContinuation()) {
                frontierReady = false;
                coverage.windows = {passage.to, {}};
                ++recovery.connections;
            } else if (recovery.stop)
                recovery.phase = JourneyRecoveryPhase::restarted;
        }
        if (execution->arrival()) {
            phase = JourneyPhase::arrived;
            recovery.phase = JourneyRecoveryPhase::arrived;
        } else if (const auto stopped = execution->stopped()) {
            coverage.windows = {};
            if (inspection.directClosed && !recovery.stop
                && recovery.phase != JourneyRecoveryPhase::cancelled
                && recovery.phase != JourneyRecoveryPhase::refused) {
                recovery.stop = stopped;
                const bool waits = inspection.missingDetail.has_value();
                recovery.phase = waits ? JourneyRecoveryPhase::waitingForDetail
                                       : JourneyRecoveryPhase::replanning;
                phase = waits ? JourneyPhase::stopped : JourneyPhase::planning;
                if (waits)
                    backlog = 0;
            } else {
                phase = JourneyPhase::stopped;
            }
        } else if (update.report.phase == ExecutionPhase::failed)
            fail("Execution regionale refusee");
        else if (update.report.interruptionRequested)
            braking();
    }
    void braking() noexcept {
        phase = JourneyPhase::stopping;
        if (recovery.phase == JourneyRecoveryPhase::cancelled
            || recovery.phase == JourneyRecoveryPhase::refused)
            return;
        if (recovery.phase != JourneyRecoveryPhase::braking)
            recovery.trigger = executionProblem;
        recovery.phase = JourneyRecoveryPhase::braking;
    }
    void step() {
        if (execution->pending()) {
            if (host.stopping())
                host.safetyTick(settings.physicalStep, physical);
            const auto pending = *execution->pending();
            settle(pending, host.reconcile(pending.execution(), pending.sequence(), physical));
            return;
        }
        const auto observed = host.observe(body, physical);
        if (frontierReady && inspection.alternateSelected && phase == JourneyPhase::executing
            && observed.state != passage.frontier) {
            passage.permit.revision = ++permitRevision;
            passage.frontier = observed.state;
            const auto renewed = host.offerRegionalContinuation(passage, physical);
            if (renewed.issue == ExecutionIssue::none) {
                submit(execution->proposeRegionalContinuation(observed, passage.permit));
                return;
            }
            executionProblem = renewed;
            execution->requestInterruption();
            braking();
            return;
        }
        submit(execution->propose(observed, settings.physicalStep));
    }
    void submit(const ExecutionProposal& proposal) {
        executionProblem = proposal.update.report.problem;
        if (proposal.command) {
            const auto& command = *proposal.command;
            lastCommand = JourneyCommand{command.execution(),
                                         command.sequence(),
                                         command.kind(),
                                         proposal.update.report.movementIndex,
                                         command.candidate().request().initial.velocity,
                                         command.candidate().request().terminal.velocity,
                                         command.phaseFinal()};
            settle(command, host.submit(command, physical));
        } else if (proposal.update.report.interruptionRequested) {
            braking();
        } else if (proposal.update.report.phase == ExecutionPhase::failed) {
            fail("Proposition regionale refusee");
        }
    }
    bool running() const noexcept {
        return phase == JourneyPhase::ready || phase == JourneyPhase::executing
               || phase == JourneyPhase::stopping;
    }
    Status publishAvailability(SourceRevision missing) noexcept {
        if (cancel || !inspection.missingDetail
            || (!running() && recovery.phase != JourneyRecoveryPhase::waitingForDetail))
            return Status::stale;
        const auto status = route.restoreAlternate(missing);
        if (status == Status::ready)
            detailPublished = true;
        return status;
    }
    void frame(double elapsed) {
        try {
            if (cancel) {
                cancel = false;
                recovery.phase = JourneyRecoveryPhase::cancelled;
                inspection.missingDetail.reset();
                detailPublished = false;
                if (execution && (host.snapshot().owner || execution->pending())) {
                    execution->requestInterruption();
                    braking();
                } else {
                    execution.reset();
                    coverage.windows = {};
                    phase = JourneyPhase::stopped;
                }
            }
            if (recovery.phase == JourneyRecoveryPhase::waitingForDetail) {
                // O(1) wait state. An idle frame neither acquires detail nor
                // adds to the movement clock backlog.
                if (detailPublished) {
                    inspection.missingDetail.reset();
                    detailPublished = false;
                    recovery.phase = JourneyRecoveryPhase::replanning;
                    phase = JourneyPhase::planning;
                }
                return;
            }
            if (phase == JourneyPhase::idle || phase == JourneyPhase::planning) {
                plan();
                return;
            }
            if (!advanceFrameClock(
                    elapsed,
                    settings,
                    backlog,
                    [this] { return running(); },
                    [this] { return host.snapshot().time; },
                    [this] { step(); }))
                fail("Horloge du scenario regional invalide");
        } catch (const std::exception&) {
            executionProblem = host.physicsProblem();
            fail("Validation physique regionale interrompue");
        }
    }

    const RegionalRecoverySettings demo;
    const double impulse;
    const RegionalRecoveryMode mode;
    std::pmr::memory_resource& memory;
    const JourneySettings settings;
    const NavigationConfiguration configuration;
    SceneWorld world;
    const std::shared_ptr<const MovementModel> model;
    RecoveryRoute route;
    WindowCoverage coverage;
    ForceHost host;
    WorkBudget navigation, physics;
    WorkContext physical;
    RegionalRouteRepair repair;
    std::optional<MovementExecution> execution;
    ForceRegionalPassage passage{};
    SearchReport search{};
    NavigationProblem navigationProblem{};
    ExecutionProblem executionProblem{};
    JourneyRecoveryInspection recovery;
    RegionalJourneyInspection inspection;
    std::optional<JourneyCommand> lastCommand;
    std::array<PredictionSegment, 3> guide;
    std::array<PredictionSegment, 1> closed;
    std::size_t guideSize{};
    std::size_t firstGuideSize{};
    std::uint64_t permitRevision{};
    std::string_view problem;
    JourneyPhase phase{JourneyPhase::idle};
    double backlog{};
    bool frontierReady{}, cancel{}, detailPublished{};
};

RegionalJourney::RegionalJourney(const PreviewScene& scene,
                                 RegionalRecoverySettings demo,
                                 double impulse,
                                 std::pmr::memory_resource& memory,
                                 RegionalRecoveryMode mode)
    : attempt_(std::make_unique<Attempt>(scene, demo, impulse, memory, mode)) {}
RegionalJourney::~RegionalJourney() = default;
void RegionalJourney::frame(double elapsed) {
    attempt_->frame(elapsed);
}
SearchSourceStatus RegionalJourney::publishAvailability(SourceRevision missing) noexcept {
    return attempt_->publishAvailability(missing);
}
bool RegionalJourney::finished() const noexcept {
    const auto& a = *attempt_;
    return a.phase == JourneyPhase::arrived && a.inspection.alternateObserved
           && a.recovery.stop.has_value();
}
bool RegionalJourney::request(JourneyAction action) noexcept {
    auto& a = *attempt_;
    if (action != JourneyAction::interrupt || a.cancel
        || (!a.running() && a.phase != JourneyPhase::planning
            && a.recovery.phase != JourneyRecoveryPhase::waitingForDetail))
        return false;
    a.cancel = true;
    return true;
}
EditReport RegionalJourney::editReport() const noexcept {
    return {EditPhase::none, EditIssue::none, attempt_->world.revision()};
}
const JourneySettings& RegionalJourney::settings() const noexcept {
    return attempt_->settings;
}
const NavigationConfiguration& RegionalJourney::configuration() const noexcept {
    return attempt_->configuration;
}
JourneyReport RegionalJourney::report() const noexcept {
    const auto& a = *attempt_;
    auto regional = a.inspection;
    regional.residentBytes = a.execution ? a.execution->regionalResidentBytes() : 0;
    return {.phase = a.phase,
            .playing = a.running(),
            .pending = a.cancel || (a.execution && a.execution->pending()),
            .navigationWork = a.navigation.used(),
            .physicalWork = a.physics.used(),
            .backlog = a.backlog,
            .action = a.execution ? a.execution->report().movementIndex + 1 : 0,
            .model = simulation::demonstration::keys::flight,
            .problem = a.problem,
            .search = a.search,
            .source = a.navigationProblem.source,
            .execution = a.executionProblem,
            .navigation = a.navigationProblem,
            .command = a.lastCommand,
            .recovery = a.recovery,
            .regional = regional};
}
JourneyView RegionalJourney::view() const noexcept {
    const auto& a = *attempt_;
    return {.observation = a.host.snapshot(),
            .prediction = std::span(a.guide).first(a.guideSize),
            .steeringTarget =
                a.recovery.stop ? std::optional{SteeringTargetView{a.recovery.stop->state.position,
                                                                   a.demo.stopMarkerRadius}}
                                : std::nullopt,
            .closedRegionalGuide = a.inspection.directClosed
                                       ? std::span<const PredictionSegment>(a.closed)
                                       : std::span<const PredictionSegment>{}};
}
}
