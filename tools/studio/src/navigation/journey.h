// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "detail/refused_departure.h"
#include "simulation/linear_neighbor.h"
#include "presentation/player_gaze.h"
#include "scene/preview.h"
#include "simulation/scene_world.h"
#include <rgn/movement/movement_builder.h>
#include <rgn/navigation/navigation.h>
#include <array>
#include <string>
#include <variant>

namespace rgn::studio {
struct VolumeJourneySettings {
    MovementDescription movement;
    double duration;
    VolumeMovementLimits source;
    std::vector<VolumeMovementVariant> variants;
    std::optional<double> generationDistance;
};
struct MixedPort {
    Vec3 supported, airborne, departureVelocity;
    bool valid() const noexcept {
        return supported.finite() && airborne.finite() && departureVelocity.finite();
    }
};
struct MixedJourneySettings {
    std::array<MixedPort, 2> ports;
    MovementDescription transfer;
    double duration;
};
struct JourneyProfileSettings {
    std::uint64_t work;
    MovementCatalogueLimits catalogue, resolution;
    std::size_t maximumFollowingCandidates, maximumFollowingBytes;
};
struct JourneySmoothingSettings {
    bool enabled;
    SmoothingSettings settings;
    std::vector<std::string> models; // explicit keys from this HOST's selected profile
    bool allowReshape{};
};
struct JourneyFollowingSettings {
    bool enabled;
    SteeringSettings steering;
    PathFollowingSettings settings;
    std::vector<double> weights;
    std::size_t maximumPolicyBytes;
    std::vector<std::string> models; // explicit HOST permission, never automatic selection
};
// An opt-in Studio host profile. Tokens encode Cayley parameters in actuator.chart.
struct OrientedJourneySettings {
    std::string key;
    std::shared_ptr<const MovementModel> model;
    simulation::YawActuatorSettings actuator;
    double duration, maximumDistance;
    std::uint64_t spawn, goal;
    std::vector<std::uint64_t> groundVariants;
};
struct JourneyPartialSettings {
    NavigationPartialMode mode;
    std::string hold;
    double duration, minimumProgress;
};
struct JourneySettings {
    MovementDescription walk, dash, jump;
    std::array<double, 3> durations;
    GroundMovementSettings generation;
    GroundMovementLimits sourceLimits;
    MovementChecks checks;
    SearchLimits searchLimits;
    MovementExecutionSettings execution;
    simulation::ForceBodySettings physics;
    Vec3 gravity;
    unsigned maximumSubdivision;
    std::uint64_t navigationWork, physicalWork, searchExpansionsPerTick;
    double physicalStep, playbackRate;
    std::size_t maximumStepsPerFrame, previewSamplesPerAction, maximumPreviewBytes,
        maximumPathBytes;
    MovementSequenceLimits sequenceLimits;
    std::string strategy;
    std::size_t maximumStrategyKeyLength;
    JourneyProfileSettings profile;
    std::optional<VolumeJourneySettings> volume;
    JourneySmoothingSettings smoothing;
    JourneyFollowingSettings following;
    // Host generation envelope, distinct from immutable physical model limits.
    // nullopt inherits maximumRange; explicit zero forbids nonzero transitions.
    std::array<std::optional<double>, 3> generationDistances;
    std::optional<MixedJourneySettings> mixed{};
    std::optional<GazeSettings> gaze{};
    bool resumeAfterDeviation{};
    bool rerouteAfterExternalRefusal{};
    std::optional<OrientedJourneySettings> orientation{};
    std::optional<MovementRoutePreference> routePreference{};
    std::optional<JourneyPartialSettings> partialRoute{};
};
JourneySettings defaultJourneySettings();
JourneySettings defaultVolumeJourneySettings();
JourneySettings defaultMixedJourneySettings();
JourneySettings defaultExternalJourneySettings();
simulation::LinearNeighborSettings defaultExternalNeighbor(ExternalNeighborScene);
simulation::SceneWorld makeSceneWorld(const PreviewScene&,
                                      const JourneySettings&,
                                      MovementBody,
                                      bool borrowSceneObstacles = false);
enum class JourneyPhase {
    idle,
    planning,
    ready,
    executing,
    stopping,
    arrived,
    stopped,
    failed,
    completed // Bounded local phases, without a destination-arrival claim.
};
struct PredictionSegment {
    Vec3 from, to;
    std::size_t model;
};
struct SteeringTargetView {
    Vec3 position;
    double markerRadius;
};
struct JourneyView {
    MovementObservation observation;
    // Prepared guide only; following may change realized velocities/curves.
    std::span<const PredictionSegment> prediction;
    std::optional<MovementObservation> companion{};
    std::span<const PredictionSegment> companionPrediction{};
    std::span<const Aabb> companionParts{};
    std::optional<SteeringTargetView> steeringTarget{};
    std::optional<GazeCue> gaze{};
    bool gazeUnavailable{};
    std::span<const PredictionSegment> closedRegionalGuide{};
    std::optional<simulation::YawHeading> observedHeading{};
};
enum class JourneyAction {
    none,
    planForward,
    planReverse,
    resumePartial,
    play,
    pause,
    step,
    interrupt
};
enum class EditPhase {
    none,
    queued,
    waitingForStop,
    published,
    refused
};
enum class EditIssue {
    none,
    geometryLimit,
    buildOrDefinition,
    settings,
    bodyShape,
    bodyState,
    collision,
    allocation,
    revisionExhausted,
    workLimit
};
struct EditReport {
    EditPhase phase;
    EditIssue issue;
    SourceRevision revision;
};
struct JourneyProposal {
    SourceRevision revision;
    std::size_t phases;
    double cost;
};
struct JourneyCommand {
    SourceRevision execution;
    std::uint64_t sequence;
    MovementCommandKind kind;
    std::size_t phase;
    Vec3 initialVelocity, terminalVelocity; // physical frame; no applied-effect claim
    bool phaseFinal{};
};
struct ExternalInspection {
    bool sampled, boundsValid;
    std::optional<ExecutionReceipt> receipt;
    bool detourPrepared{};
};
struct LocalSteeringInspection {
    bool targetChanged, proofRevoked;
    std::optional<MovementObservation> boundary;
};
enum class JourneyRecoveryPhase {
    tracking,
    connecting,
    braking,
    replanning,
    restarted,
    arrived,
    refused,
    cancelled,
    waitingForDetail
};
struct JourneyRecoveryInspection {
    JourneyRecoveryPhase phase{JourneyRecoveryPhase::tracking};
    std::size_t connections{};
    std::optional<MovementObservation> stop;
    ExecutionProblem trigger;
};
struct CoordinatedRecoveryInspection {
    JourneyRecoveryPhase phase;
    ExecutionProblem trigger;
    std::optional<std::array<MovementObservation, 2>> stop;
};
struct CoordinationInspection {
    std::array<SearchReport, 2> routes;
    SearchReport calendar;
    std::size_t settledSlots{};
    std::size_t settledWindows{};
    std::array<std::uint64_t, 2> completedPhases{};
    std::array<bool, 2> moving{};
    std::array<std::optional<ExecutionReceipt>, 2> receipts;
    std::optional<CoordinatedRecoveryInspection> recovery;
    std::size_t memberCount{2};
};
struct RegionalJourneyInspection {
    bool directClosed{}, alternateSelected{}, alternateObserved{};
    std::size_t residentBytes{}, peakResidentBytes{};
    std::optional<ExecutionReceiptStatus> lastReceipt;
    std::optional<SourceRevision> missingDetail;
};
struct PassageStreamingReport {
    std::size_t frames{}, submissions{}, publications{}, discarded{}, acquisitions{};
    std::size_t residentBytes{}, peakBytes{}, reservedBytes{}, controlBytes{};
    std::uint64_t ownerWork{}, constructionWork{}, maximumOwnerNanoseconds{};
};
struct RegionalPassageInspection {
    std::array<std::optional<std::size_t>, 2> order;
    std::array<std::optional<double>, 2> arrivals;
    std::size_t transfers, unknownReceipts, residentBytes, peakResidentBytes;
    std::optional<ExecutionReceiptStatus> lastTransfer;
    bool protectedHold;
    std::optional<ExecutionReceiptStatus> lastStop;
    std::uint64_t fallbackWork;
    std::size_t completedPassages, routeBytes, transactionBytes;
    std::size_t detailBytes, peakDetailBytes, regionalBytes, peakRegionalBytes, detailBuilds,
        detailHits;
    std::uint64_t detailWork;
    std::size_t indexBytes, peakIndexBytes;
    std::uint64_t indexWork;
    std::optional<SourceRevision> missingDetail{};
    bool detailCancelled{};
    std::optional<PassageStreamingReport> streaming{};
};
struct JourneyLinkInspection {
    SearchSourceStatus status;
    std::uint64_t accepted{}, refused{}, work{};
    std::optional<Vec3> firstRefusedAt;
    MovementRefusal firstRefusal{MovementRefusal::none};
};
// Editable Studio positions use scene-local coordinates in both domains.
// A slot is an application candidate ID, independent of native graph IDs.
struct JourneyDestination {
    Vec3 position;
    NavigationSourceDomain domain;
    bool allowed{true};
    double terminalCost{};
};
using JourneyDestinations = std::array<JourneyDestination, 3>;
struct JourneyDestinationView {
    std::span<const DestinationRank> entries;
    const JourneyDestinations& candidates;
    NavigationDestinationReport report;
    NavigationProblem problem;
    bool selectable;
};
struct JourneyReport {
    JourneyPhase phase;
    bool playing, pending;
    std::uint64_t navigationWork, physicalWork;
    double backlog;
    std::size_t action;
    std::string_view model, problem;
    SearchReport search;
    SearchSourceStatus source;
    ExecutionProblem execution;
    NavigationProblem navigation;
    // Last preparation stages, not a live validity certificate or observation.
    // Cleared by a new plan/published edit; retained on failure for inspection.
    std::optional<JourneyProposal> proposal;
    std::optional<NavigationSmoothing> smoothing;
    std::optional<NavigationAdmission> following;
    std::optional<MovementPhasePolicyReport> policy;
    std::optional<JourneyCommand> command;
    std::optional<CoordinationInspection> coordination{};
    std::optional<ExternalInspection> external{};
    std::optional<LocalSteeringInspection> localSteering{};
    std::optional<JourneyRecoveryInspection> recovery{};
    std::optional<RegionalJourneyInspection> regional{};
    std::optional<RegionalPassageInspection> passage{};
    std::optional<JourneyLinkInspection> links{};
    struct PartialRoute {
        NavigationPartialRoute route;
        bool observed, resumable;
    };
    std::optional<PartialRoute> partialRoute{};
};
// GUI submits bounded intents and borrows read-only facts. It cannot call the
// actuator or advance physics. Composition schedules frame() independently.
class JourneyControl {
public:
    virtual ~JourneyControl() = default;
    virtual bool request(JourneyAction) noexcept = 0;
    virtual bool requestLinkInspection() noexcept {
        return false;
    }
    virtual bool supportsDestinationRanking() const noexcept {
        return false;
    }
    virtual bool requestDestinations(const JourneyDestinations&) noexcept {
        return false;
    }
    virtual bool requestDestination(std::uint64_t) noexcept {
        return false;
    }
    virtual std::optional<JourneyDestinationView> destinationRanking() const noexcept {
        return {};
    }
    virtual JourneyReport report() const noexcept = 0;
    virtual JourneyView view() const noexcept = 0;
    virtual bool requestEdit(const PreviewDefinition&, const JourneySettings&) = 0;
    virtual EditReport editReport() const noexcept = 0;
    virtual const JourneySettings& settings() const noexcept = 0;
    virtual const NavigationConfiguration& configuration() const noexcept = 0;
};
// Private development composition. Kernel contracts choose/validate/track;
// the shared development host alone owns physical effects. No GPU or IO.
class SceneJourney final : public JourneyControl {
public:
    SceneJourney(PreviewScene&,
                 SceneBuilders,
                 JourneySettings,
                 MovementBody,
                 std::pmr::memory_resource&,
                 std::optional<simulation::LinearNeighborSettings> neighbor = {});
    ~SceneJourney();
    bool plan(bool reverse = false);
    void play() noexcept;
    void pause() noexcept {
        playing_ = false;
        simulationRunning_ = false;
    }
    void interrupt() noexcept;
    // Development input on an engaged body. The host publishes the impulse
    // as a new physical observation without changing the execution owner.
    bool disturb(Vec3 impulse);
    void step();
    void frame(double elapsedSeconds);
    JourneyView view() const noexcept override;
    bool request(JourneyAction) noexcept override;
    bool requestLinkInspection() noexcept override;
    bool supportsDestinationRanking() const noexcept override;
    bool requestDestinations(const JourneyDestinations&) noexcept override;
    bool requestDestination(std::uint64_t) noexcept override;
    std::optional<JourneyDestinationView> destinationRanking() const noexcept override;
    JourneyReport report() const noexcept override;
    bool requestEdit(const PreviewDefinition&, const JourneySettings&) override;
    EditReport editReport() const noexcept override {
        return {editPhase_, editIssue_, scene_.revision()};
    }
    const JourneySettings& settings() const noexcept override {
        return settings_;
    }
    const NavigationConfiguration& configuration() const noexcept override {
        return configured_;
    }
    JourneyPhase phase() const noexcept {
        return phase_;
    }
    bool awaitingCanonicalAdmission() const noexcept {
        return phase_ == JourneyPhase::ready && plan_ != nullptr;
    }
    bool playing() const noexcept {
        return running();
    }
    double backlogSeconds() const noexcept {
        return accumulated_;
    }
    std::string_view problem() const noexcept {
        return problem_;
    }
    std::uint64_t navigationUsed() const noexcept {
        return navigation_ ? navigation_->used() : 0;
    }
    std::uint64_t physicalUsed() const noexcept {
        return physical_ ? physical_->used() : 0;
    }
    const SearchReport& searchReport() const noexcept {
        return navigationReport_.search;
    }
    const ExecutionProblem& executionProblem() const noexcept {
        return executionProblem_;
    }
    std::size_t actionIndex() const noexcept {
        return next_;
    }
    std::string_view currentModel() const noexcept {
        return modelName_;
    }

private:
    friend class CoordinatedJourney;
    Vec3 displayOrigin() const noexcept {
        return scene_.definition().domain == SceneDomain::volume ? scene_.definition().origin
                                                                 : Vec3{};
    }
    bool airborneIdle() const noexcept {
        if (!settings_.volume || !physical_ || neighbor_)
            return false;
        const bool settled = phase_ == JourneyPhase::arrived || phase_ == JourneyPhase::stopped;
        if (!settings_.mixed)
            return settled;
        const auto observed = host_.snapshot();
        return !observed.owner && !observed.state.support && !physical_->exhausted()
               && (settled || phase_ == JourneyPhase::failed);
    }
    bool running() const noexcept {
        return playing_ || (simulationRunning_ && airborneIdle());
    }
    static NavigationConfiguration profile(const JourneySettings&,
                                           SourceRevision,
                                           std::pmr::memory_resource&,
                                           std::string_view movement = {});
    struct EditRequest {
        PreviewDefinition definition;
        JourneySettings settings;
    };
    struct EditCandidate;
    struct RecoveryIntent {
        SourceRevision source;
        bool reverse;
        JourneyRecoveryInspection inspection{};
    };
    struct PartialStop {
        NavigationPartialContinuation proof;
        NavigationPartialRoute route;
        std::string hold;
        bool reverse;
    };
    bool planAttempt(bool reverse, bool restarting, bool resumingPartial = false);
    bool matchesPartialStop(const MovementObservation&) const noexcept;
    bool canResumePartial() const noexcept;
    bool resumePartial();
    bool beginAttempt(std::optional<bool> direction, bool restarting);
    NavigationBuilder planBuilder(MovementWorld&);
    void rankDestinations(const JourneyDestinations&);
    void openDestination(std::uint64_t);
    void retirePlanner() noexcept;
    void stageEdit();
    void publishEdit();
    void retireRoute() noexcept;
    void advance();
    void found();
    void admitPrepared();
    void synchronize();
    void settleCommand(const ExecutionReceipt&);
    bool currentExternalDeparture() const noexcept;
    bool restartExternal();
    void refreshNeighbor() noexcept;
    void fail(const char*);
    const CatalogueMovement& modelEntry(const MovementModel&) const;
    std::size_t modelIndex(const MovementModel&) const;
    PreviewScene& scene_;
    SceneBuilders builders_;
    JourneySettings settings_;
    MovementBody body_;
    std::pmr::memory_resource& memory_;
    NavigationConfiguration configured_;
    SearchRegistry searches_;
    std::shared_ptr<const SteeringRegistry> steering_;
    simulation::SceneWorld world_;
    std::optional<simulation::LinearNeighbor> neighbor_;
    std::optional<MovementObservation> lastNeighbor_;
    simulation::ForceHost host_;
    std::optional<WorkBudget> navigation_, physical_;
    struct RankedDestinations {
        NavigationDestinationBuild build;
        JourneyDestinations candidates;
        MovementObservation origin;
        bool selectable;
    };
    std::optional<RankedDestinations> ranked_;
    std::optional<navigation_detail::RefusedDeparture> externalDeparture_;
    std::unique_ptr<NavigationPlan> plan_;
    std::vector<PredictionSegment> prediction_;
    GazeTrack gaze_;
    std::optional<MovementExecution> execution_;
    NavigationReport navigationReport_{};
    ExecutionProblem executionProblem_{};
    std::optional<JourneyProposal> proposal_;
    std::optional<JourneyLinkInspection> links_;
    std::optional<NavigationSmoothing> smoothing_;
    std::optional<NavigationAdmission> following_;
    std::optional<MovementPhasePolicyReport> policy_;
    std::optional<JourneyCommand> command_;
    std::optional<RecoveryIntent> recovery_;
    std::optional<PartialStop> partialStop_;
    bool reverse_{};
    bool externalRerouteAllowed_{};
    JourneyPhase phase_{JourneyPhase::idle};
    bool playing_{}, simulationRunning_{};
    bool gazeUnavailable_{};
    double accumulated_{};
    std::uint64_t attempt_{};
    std::size_t next_{};
    std::string problem_;
    std::string_view modelName_;
    JourneyAction queued_{JourneyAction::none};
    struct DestinationChoice {
        std::uint64_t id;
    };
    std::variant<std::monostate, JourneyDestinations, DestinationChoice> destinationCommand_;
    bool inspectNextPlan_{};
    std::optional<EditRequest> requestedEdit_;
    std::unique_ptr<EditCandidate> pendingEdit_;
    EditPhase editPhase_{EditPhase::none};
    EditIssue editIssue_{EditIssue::none};
};
const char* journeyPhaseName(JourneyPhase) noexcept;
const char* journeyRecoveryPhaseName(JourneyRecoveryPhase) noexcept;
const char* editPhaseName(EditPhase) noexcept;
const char* editIssueName(EditIssue) noexcept;
} // namespace rgn::studio
