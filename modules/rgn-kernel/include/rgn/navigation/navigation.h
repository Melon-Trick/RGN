// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/navigation/configuration.h>
#include <rgn/navigation/frame.h>
#include <rgn/navigation/profile.h>
#include <rgn/navigation/source_composition.h>
#include <rgn/navigation/steering_execution.h>
#include <rgn/navigation/steering_configuration.h>
#include <rgn/planning/destination_ranking.h>
#include <rgn/planning/search_registry.h>
#include <rgn/planning/ground_movement.h>
#include <rgn/planning/volume_movement.h>
#include <rgn/planning/incremental_search.h>

namespace rgn {
class RegionalRouteRepair;
class RegionalRouteRefinement;
struct RegionalRefinementLimits;
struct RegionalStoppedDeparture;
struct RegionalStopOrigin;
struct MovementSourceLink;

enum class NavigationPhase {
    planning,
    ready,
    failed,
    cancelled
};
enum class NavigationIssue {
    none,
    invalidSettings,
    invalidInput,
    source,
    strategy,
    search,
    path,
    movement,
    stale,
    workLimit,
    memoryLimit,
    allocationFailure,
    callbackFailure,
    unsupported,
    // A completed search with full coverage of its graph or local window.
    noPath
};
// Declaration-only admission before source construction. Opening rechecks the
// frame and pose capability on the actual world captures.
[[nodiscard]] std::optional<SourceRevision>
requiredFollowingFrame(const NavigationSettings&) noexcept;
[[nodiscard]] NavigationIssue followingWorldIssue(std::optional<SourceRevision> requiredFrame,
                                                  SourceRevision liveFrame,
                                                  bool planningPoseAvailable) noexcept;
struct NavigationProblem {
    NavigationIssue issue{NavigationIssue::none};
    SearchSourceStatus source{SearchSourceStatus::ready};
    SearchCreationStatus strategy{SearchCreationStatus::ready};
    MovementStatus movement{MovementStatus::ready};
    MovementRefusal refusal{MovementRefusal::none};
};
struct NavigationStopConnector {
    std::shared_ptr<const MovementModel> model;
    double duration;
};
// Immutable facts of a confirmed, released stop. Host state IDs retain their
// external lifetime/epoch contract. capture() observes an applied interruption.
class NavigationStop {
public:
    static std::optional<NavigationStop> capture(const MovementExecution&) noexcept;
    const MovementObservation& observation() const noexcept {
        return observation_;
    }
    SourceRevision executionRevision() const noexcept {
        return execution_;
    }

private:
    friend class NavigationPartialContinuation;
    NavigationStop(MovementObservation observation, SourceRevision execution) noexcept
        : observation_(observation), execution_(execution) {}
    MovementObservation observation_;
    SourceRevision execution_;
};
// A completed, released hold and its original destination. Copies share only
// the goal data; they borrow neither the world nor the previous execution.
class NavigationPartialContinuation {
public:
    [[nodiscard]] static std::optional<NavigationPartialContinuation>
    capture(const MovementExecution&) noexcept;
    NavigationPartialContinuation(const NavigationPartialContinuation&) noexcept = default;
    NavigationPartialContinuation&
    operator=(const NavigationPartialContinuation&) noexcept = default;
    const NavigationStop& stop() const noexcept {
        return stop_;
    }
    const MovementState& originalGoal() const noexcept {
        return goal_->common;
    }

private:
    friend class AgentPlanRequest;
    NavigationPartialContinuation(
        NavigationStop stop, std::shared_ptr<const MovementExecution::PartialGoal> goal) noexcept
        : stop_(stop), goal_(std::move(goal)) {}
    NavigationStop stop_;
    std::shared_ptr<const MovementExecution::PartialGoal> goal_;
};
enum class NavigationAdmissionStatus {
    ready,
    notReady,
    authorityUnresolved,
    refused
};
struct NavigationFollowingInput {
    std::shared_ptr<const SteeringRegistry> registry;
    PathFollowingPermissions permissions;
    SourceRevision policy;
    std::shared_ptr<PathSteeringProgramSource> programSource{};
};
struct NavigationFollowingReport {
    SourceRevision input, policy, permissions, configuration;
    MovementStatus status;
    PathFollowingBuildStatistics statistics;
};
struct NavigationAdmission {
    NavigationAdmissionStatus status;
    NavigationProblem problem;
    std::optional<NavigationFollowingReport> following;
    // Transfer/adoption, NEVER physical application. Post-commit failure is
    // still committed; retain the existing owner until authority is resolved.
    bool committed{};
};
struct NavigationSmoothing {
    SmoothingReport report;
    bool committed{};
    NavigationProblem problem;
    // Entire owner call, including metadata guards; report.statistics.work
    // covers only the underlying compiler. No retained grant/registry.
    std::uint64_t work{};
    // Publication cannot be rolled back by a subsequent retirement callback.
    // A committed result may therefore also report cancellation/staleness.
    bool accepted() const noexcept {
        return committed;
    }
};
struct NavigationPartialRoute {
    MovementState originalGoal, stop; // The planning frame used for the prepared sequence.
    SearchStatus cause;
    double routeCost;
};
struct NavigationReport {
    NavigationPhase phase;
    NavigationProblem problem;
    SearchReport search;
    MovementSequenceStatistics sequence;
    // Source bytes cover GENERATED sources only; advanced borrowed source/world
    // storage remains caller-owned, not zero-memory. Control/config are separate.
    // These are stage snapshots, not summed current RSS after retirement.
    std::size_t peakPathBytes{}, peakAssemblyBytes{}, sourceResidentBytes{}, sourcePeakBytes{},
        sourceControlBytes{}, controlBytes{};
    std::optional<NavigationSourceCompositionStatistics> sourceComposition;
    std::optional<SmoothingReport> smoothing; // last published stage, not live validity
    // A ready stop trajectory, with the exact-goal outcome still in search.
    std::optional<NavigationPartialRoute> partialRoute{};
};
// One planning attempt, not a scheduler/actuator or another search engine.
// All source/world/model/profile frame semantics must agree explicitly.
// World, work and upstream outlive the plan and any transferred execution.
// Generated sources are owned; advanced borrowed sources outlive this plan.
// Owner-thread, non-reentrant. One advance invokes one common search slice,
// then (on found) assembles/prepares the whole result under cumulative quotas.
// Copy/take data never actuate. Cancellation/destruction never stops a host.
class NavigationPlan {
public:
    virtual ~NavigationPlan() = default;
    virtual const NavigationConfiguration& configuration() const noexcept = 0;
    virtual NavigationReport report() const noexcept = 0;
    // Only while the source is owned by an active planning attempt. The
    // supplied inspection grant is explicit; this does not advance the query.
    [[nodiscard]] virtual MovementLinkVisit inspectDepartureLinks(MovementLinkSink&,
                                                                  WorkContext&) noexcept {
        return {SearchSourceStatus::unsupported};
    }
    virtual NavigationReport advance(std::uint64_t maximumExpansions) = 0;
    // One borrowed observer per slice. Extensions without instrumentation
    // still advance and emit no evidence. Silence is not a refusal.
    virtual NavigationReport advanceObserved(std::uint64_t maximum, MovementSearchObserver&) {
        return advance(maximum);
    }
    // Opt-in cooperative scheduling. The same owner retains query and grant.
    [[nodiscard]] virtual NavigationFrameReport advanceFrame(NavigationFrameLimits) {
        return {};
    }
    virtual void cancel() noexcept = 0;
    // Borrowed until mutation/transfer. Explicit preparation before admission;
    // failed noncommitted attempts preserve the previous proposal, unless the
    // owner is cancelled, stale or reentered. No host effects or implicit retry.
    virtual const MovementSequence* prepared() const noexcept = 0;
    // Live bytes of the regional window while owned by this plan.
    virtual std::size_t regionalResidentBytes() const noexcept {
        return 0;
    }
    virtual NavigationSmoothing
    smooth(const SmoothingRegistry&, SmoothingPermissions, SourceRevision, WorkBudget&) = 0;
    // Regional/partial plans retain their execution-specific facts at transfer.
    virtual std::unique_ptr<MovementSequence> takeSequence() noexcept = 0;
    // One transfer, no new heap/control object. Same authority as direct users.
    virtual std::optional<MovementExecution> execution(SourceRevision) = 0;
    // Same one-time transfer into an EMPTY caller-owned slot. Execution is
    // deliberately nonmovable; never overwrite an existing authority, even
    // an unstarted/terminal one. No allocation, actuation or implicit retirement.
    virtual bool execution(std::optional<MovementExecution>&, SourceRevision) = 0;
    // Explicit execution grant outlives the transferred authority. Preparation
    // remains charged to the plan. Extensions must opt in to split accounting.
    virtual bool execution(std::optional<MovementExecution>&, SourceRevision, WorkBudget&) {
        return false;
    }
    // Stages at most one regional successor on the same execution. The host
    // owns the physical permit and its fallback. Refusal keeps the plan unless
    // its window is stale. Apply the aggregate PMR cap also when loading. The
    // current execution keeps its physical settings and cumulative work grant.
    virtual MovementStatus stageRegional(MovementExecution&, SourceRevision, std::size_t) {
        return MovementStatus::unsupported;
    }
    // Same transfer, with mandatory coordinated admission for the first
    // incoming phase. The regional permit still protects the frontier.
    virtual MovementStatus
    stageCoordinatedRegional(MovementExecution&, SourceRevision, std::size_t) {
        return MovementStatus::unsupported;
    }
    // Explicit followed transfer of the LAST proposal, into an empty slot.
    // Preparation uses its supplied grant; execution retains the original one.
    // Input spans borrow through the call; policy owns its selection and
    // permissions. An oriented profile uses the current world's capability.
    virtual NavigationAdmission follow(std::optional<MovementExecution>&,
                                       SourceRevision,
                                       NavigationFollowingInput,
                                       WorkBudget& preparationWork) = 0;
    // Active transfer declarations retained for permission projection after search retires.
    virtual std::span<const MovementSourceLink> smoothingTransfers() const noexcept {
        return {};
    }

protected:
    using PartialGoal = MovementExecution::PartialGoal;
    static MovementStatus stageRegionalExecution(MovementExecution&,
                                                 std::unique_ptr<MovementSequence>&,
                                                 std::optional<RegionalMovementWindow>&,
                                                 const MovementWorld&,
                                                 SourceRevision,
                                                 std::size_t,
                                                 bool coordinationRequired = false);
};
struct NavigationBuild {
    NavigationProblem problem;
    std::unique_ptr<NavigationPlan> plan;
};
struct NavigationDestination {
    std::uint64_t id;
    NavigationSourcePort endpoint;
    bool allowed;
    double terminalCost;
};
struct NavigationDestinationReport {
    DestinationRankingReport search{};
    SourceRevision world{};
    std::uint64_t work{};
    std::size_t peakRankingBytes{}, sourceResidentBytes{}, sourcePeakBytes{}, sourceControlBytes{};
};
// A read-only ranking with one source transfer on successful selection. Results
// remain readable afterward. The plan uses the pinned candidate topology and
// normal search strategy under the SAME work grant and upstream. No actuation.
// Borrowed builder inputs keep their existing lifetime obligations. Owner-thread
// and non-reentrant; work and upstream outlive the ranking and resulting plan.
class NavigationDestinationRanking {
public:
    NavigationDestinationRanking(NavigationDestinationRanking&&) noexcept;
    NavigationDestinationRanking& operator=(NavigationDestinationRanking&&) noexcept;
    ~NavigationDestinationRanking();
    [[nodiscard]] std::span<const DestinationRank> entries() const noexcept;
    [[nodiscard]] NavigationBuild open(std::uint64_t candidateId, SourceRevision planRevision);

private:
    friend class NavigationBuilder;
    struct Data;
    explicit NavigationDestinationRanking(std::unique_ptr<Data>) noexcept;
    std::unique_ptr<Data> data_;
};
struct NavigationDestinationBuild {
    NavigationProblem problem;
    std::optional<NavigationDestinationRanking> ranking;
    NavigationDestinationReport report{};
};
struct NavigationSessionRevisions {
    SourceRevision source, graph, request;
};
enum class NavigationSessionPhase {
    planning,
    ready,
    noPath,
    failed,
    cancelled
};
struct NavigationSessionReport {
    NavigationSessionPhase phase;
    NavigationProblem problem;
    IncrementalSearchReport search;
    SourceRevision source;
    SearchState initial, terminal;
    MovementSequenceStatistics sequence;
    // Stage/high-water snapshots, not summed RSS. Host inputs/model/program/PMR
    // storage and allocator metadata are separate. Control sizes exclude shared
    // pointer control blocks. No per-agent copy of world geometry is implied.
    std::size_t peakPathBytes{}, peakAssemblyBytes{}, sourceResidentBytes{}, sourcePeakBytes{},
        sourceControlBytes{}, graphControlBytes{}, controlBytes{}, peakUpdateBytes{};
    std::uint64_t planningWork{};
    std::optional<NavigationSourceCompositionStatistics> sourceComposition;
    std::optional<SmoothingReport> smoothing; // reset on a new planning episode
    std::optional<double> stopConnectorCost;  // outside the canonical search cost
    // Dense IDs [0, count) under source. Only populated by a provider that
    // owns and can describe this exact range.
    std::optional<std::uint64_t> canonicalStateCount;
};
struct NavigationSessionUpdate {
    IncrementalSearchUpdate search;
    bool committed;
    NavigationProblem problem;
    // Total work consumed by this composition call, including canonical-state
    // prevalidation. search.work remains the underlying solver's update work.
    std::uint64_t work{};
    // A committed update retains the supplied grant even if a subsequent
    // cancellation/callback fault terminates preparation. Never infer rollback
    // or reclaim its grant merely from a terminal disposition after commit.
    bool accepted() const noexcept {
        return committed;
    }
};
struct NavigationStoppedDeparture {
    MovementObservation observation;
    SearchState anchor;
    // Optional action incident to anchor in the current graph. Its model and
    // duration can be reused only after validating a connector from observation.
    std::optional<SearchAction> connector;
};
// Persistent planning composition, not a second execution state machine.
// Source/terminal/profile/generation are fixed. A capable strategy may select
// another canonical initial ID; its full physical state comes from the source.
// update replaces the immutable planning world and complete changes. Snapshot/world revisions must
// agree at physical preparation/admission; equality relies on honest host epochs.
// Owner-thread, non-reentrant. PMR/programs outlive retained owners; episode work
// outlives accepted replacement or completed cancellation; execution work outlives
// its authority separately. A cancel requested inside a callback settles only on
// return from the outer operation. Never release its inputs inside that callback.
// Cancelling/dropping planning never stops a body. Keep this owner alive and drive
// receipts/interruption until physical authority is resolved before destroying it.
class NavigationSession {
public:
    virtual ~NavigationSession() = default;
    virtual const NavigationConfiguration& configuration() const noexcept = 0;
    virtual NavigationSessionReport report() const noexcept = 0;
    virtual NavigationSessionReport advance(std::uint64_t maximumSteps) = 0;
    // Opt-in cooperative scheduling. The same owner retains query and grant.
    [[nodiscard]] virtual NavigationFrameReport advanceFrame(NavigationFrameLimits) {
        return {};
    }
    virtual NavigationSessionUpdate update(std::shared_ptr<MovementWorld> snapshot,
                                           const SearchChangeSet&,
                                           SourceRevision request,
                                           WorkBudget&) = 0;
    // Same source/snapshot, explicit new request/grant. No pose projection or
    // actuation; admission still requires the exact observed canonical state.
    // Extensions lacking this capability keep an explicit restart requirement.
    virtual NavigationSessionUpdate reanchor(SearchState, SourceRevision, WorkBudget&) {
        return {
            {IncrementalUpdateStatus::requiresRestart, SearchStatus::unsupported, 0}, false, {}};
    }
    // Current planning snapshot and strategy, from an applied stop and an
    // unowned sample. A newer epoch of the same world requires a fresh sample
    // of the exact stopped state and a physically validated connector.
    // Accepting a new episode neither reclaims authority nor supplies its grant.
    virtual NavigationSessionUpdate
    reanchorFromStop(const NavigationStoppedDeparture&, SourceRevision, WorkBudget&) {
        return {{IncrementalUpdateStatus::requiresRestart, SearchStatus::unsupported, 0},
                false,
                {NavigationIssue::unsupported}};
    }
    // Atomically adopt snapshot+complete changes+canonical departure, or refuse.
    // A post-commit failure remains committed, as in the fixed-start overload.
    virtual NavigationSessionUpdate update(std::shared_ptr<MovementWorld>,
                                           const SearchChangeSet&,
                                           SearchState,
                                           SourceRevision,
                                           WorkBudget&) {
        return {
            {IncrementalUpdateStatus::requiresRestart, SearchStatus::unsupported, 0}, false, {}};
    }
    virtual void cancel() noexcept = 0;
    // Copy revision-stamped planning data without actuation. prepared() is a
    // borrowed immutable proposal until the next mutation/admission, NOT proof
    // of future validity. copyPath uses the current planning grant, no new grant.
    virtual SearchCopyStatus copyPath(std::span<SearchPathStep>) noexcept = 0;
    // Immutable active composition ports in input order, borrowed through
    // this session's lifetime. Empty for sources without declared port metadata.
    // Helps publishers identify incident changes; never proves delta coverage.
    virtual std::span<const SearchState> sourcePorts() const noexcept {
        return {};
    }
    virtual const MovementSequence* prepared() const noexcept = 0;
    // Transforms only the future proposal, even while an old authority is
    // unresolved. Registry/permissions/grant are borrowed through this call.
    virtual NavigationSmoothing
    smooth(const SmoothingRegistry&, SmoothingPermissions, SourceRevision, WorkBudget&) = 0;
    // Creates the EXISTING authority, no host effects. First begin still requires
    // the host's exact observation/atomic admission. No implicit replacement of
    // a ready/engaged/unresolved authority or immediate reuse of its identity.
    virtual NavigationAdmission admit(SourceRevision execution, WorkBudget&) = 0;
    // Same owner/grant as admit; explicit selection of configured following.
    virtual NavigationAdmission
    follow(SourceRevision execution, NavigationFollowingInput, WorkBudget&) = 0;
    virtual std::optional<ExecutionReport> execution() const noexcept = 0;
    // Borrow the actual live authority until the next mutation or destruction.
    // Extensions that cannot lend it keep this capability unavailable.
    virtual const MovementExecution* currentAuthority() const noexcept {
        return nullptr;
    }
    virtual std::optional<MovementObservation> arrival() const noexcept {
        return std::nullopt;
    }
    virtual std::optional<NavigationStop> stopped() const noexcept {
        return std::nullopt;
    }
    virtual std::optional<MovementEngagement> engagement() const noexcept = 0;
    virtual std::optional<ExecutionProposal>
    propose(const MovementObservation&, double step, const AvoidancePhaseInput* = nullptr) = 0;
    virtual std::optional<ExecutionUpdate> acknowledge(const ExecutionReceipt&) = 0;
    virtual std::optional<ExecutionUpdate> requestInterruption() noexcept = 0;
    // Borrowed until the next mutation; never resubmit an unknown command.
    virtual const MovementCommand* pending() const noexcept = 0;
    virtual std::span<const MovementSourceLink> smoothingTransfers() const noexcept {
        return {};
    }
};
struct NavigationSessionBuild {
    NavigationProblem problem;
    std::unique_ptr<NavigationSession> session;
    IncrementalCreationStatus strategy{IncrementalCreationStatus::ready};
};
struct SteeringExecutionContinuation {
    SteeringExecutionBuild preparation;
    ExecutionProposal proposal;
};
namespace navigation_detail {
struct Context;
}
class NavigationContext;
enum class NavigationContextMemory {
    wholeContext,
    copiedInputs
};
struct NavigationContextLimits {
    std::size_t maximumChoices, maximumDurations, maximumVariants, maximumBytes;
    // copiedInputs bounds the copied tables. The fixed context object is then
    // allocated from the caller's upstream and reported separately.
    NavigationContextMemory memory{NavigationContextMemory::wholeContext};
};
// New context/control allocation and table payload only. Inherited geometry,
// registries, models and configuration are excluded. Quota owner/control and
// upstream metadata remain separate; these counters are neither RSS nor CPU.
struct NavigationContextStatistics {
    std::uint64_t work{};
    std::size_t choices{}, durations{}, variants{}, residentBytes{}, peakBytes{},
        quotaControlBytes{}, contextControlBytes{};
};
// Transferable request values: endpoints are copied, profile snapshots/worlds
// are shared owners. PMR and external model lifetimes still apply. Setters are
// serialized; opening applies no host effect and creates no second authority.
class AgentPlanRequest {
public:
    explicit AgentPlanRequest(MovementBody body) noexcept : body_(body) {}
    AgentPlanRequest& usingProfile(const NavigationProfile& profile) noexcept {
        // O(1) shared snapshots. Pin the previous pair until both new members
        // are published; retirement callbacks cannot observe a half-profile.
        // Last-owner retirement/model/allocator costs are excluded.
        auto previous = profile_;
        profile_ = profile;
        return *this;
    }
    AgentPlanRequest& in(std::shared_ptr<MovementWorld> world) noexcept {
        current_ = std::move(world);
        return *this;
    }
    // Session-only snapshot; a static opening refuses an explicit planning input.
    AgentPlanRequest& planning(std::shared_ptr<MovementWorld> snapshot) noexcept {
        snapshot_ = std::move(snapshot);
        return *this;
    }
    // Untagged setters restore the source's default endpoint domain.
    // Tagged states are expressed in that domain's canonical frame; the
    // resulting physical sequence and admission use the common frame.
    AgentPlanRequest& from(MovementState state) noexcept {
        initial_ = Endpoint{state, {}};
        return *this;
    }
    AgentPlanRequest& from(NavigationSourceDomain domain, MovementState state) noexcept {
        initial_ = Endpoint{state, domain};
        return *this;
    }
    // Copies checked stop metadata, no reference to the previous owner. A
    // missing proof is an explicit invalid request. from selects a new canonical
    // anchor; when absent the observed stopped state supplies the initial value.
    AgentPlanRequest& afterStop(std::optional<NavigationStop>,
                                MovementObservation,
                                std::optional<NavigationStopConnector> = {}) noexcept;
    // Reuses the stopped-departure checks and the original domain-local goal.
    // Open with a fresh grant and, when needed, select a canonical anchor via from().
    AgentPlanRequest& resume(std::optional<NavigationPartialContinuation>,
                             MovementObservation,
                             std::optional<NavigationStopConnector> = {}) noexcept;
    AgentPlanRequest& goal(MovementState state) noexcept {
        goal_ = Endpoint{state, {}};
        return *this;
    }
    AgentPlanRequest& goal(NavigationSourceDomain domain, MovementState state) noexcept {
        goal_ = Endpoint{state, domain};
        return *this;
    }
    // Autonomous terminal only for requests created by a captured context.
    // Still opens the existing plan/session, without advance/admission/effects.
    NavigationBuild open(SourceRevision, WorkBudget&, std::pmr::memory_resource&) const;
    NavigationSessionBuild
    openSession(NavigationSessionRevisions, WorkBudget&, std::pmr::memory_resource&) const;
    // Captured context terminal. Use from() with domain-tagged candidates; this
    // query is exclusive with goal(), planning() and afterStop().
    [[nodiscard]] NavigationDestinationBuild rank(std::span<const NavigationDestination>,
                                                  SourceRevision,
                                                  WorkBudget&,
                                                  std::pmr::memory_resource&) const;

private:
    friend class NavigationBuilder;
    friend class NavigationContext;
    std::shared_ptr<const navigation_detail::Context> context_;
    MovementBody body_;
    struct Endpoint {
        MovementState state;
        std::optional<NavigationSourceDomain> domain;
    };
    std::optional<Endpoint> initial_, goal_;
    std::optional<NavigationProfile> profile_;
    // Engaged null is an explicit invalid input, never inheritance.
    std::optional<std::shared_ptr<MovementWorld>> current_, snapshot_;
    struct StoppedInput {
        NavigationProblem problem;
        MovementObservation observation;
        SourceRevision previousExecution;
        std::optional<NavigationStopConnector> connector;
        std::shared_ptr<const MovementExecution::PartialGoal> partialGoal;
    };
    std::optional<StoppedInput> stopped_;
};

[[nodiscard]] inline AgentPlanRequest agent(MovementBody body) noexcept {
    return AgentPlanRequest(body);
}

// Immutable setup, no graph/agent/execution state. Shares source geometry and
// registries; captured tables/PMR outlive all copies and created requests.
// Host inputs/registries remain immutable or externally serialized as required.
class NavigationContext {
public:
    AgentPlanRequest agent(MovementBody) const noexcept;

private:
    friend class NavigationBuilder;
    explicit NavigationContext(std::shared_ptr<const navigation_detail::Context> data) noexcept
        : data_(std::move(data)) {}
    std::shared_ptr<const navigation_detail::Context> data_;
};
struct NavigationContextBuild {
    NavigationProblem problem;
    std::optional<NavigationContext> context;
    NavigationContextStatistics statistics;
};

// Setup spans/config/registries are borrowed through build. Owned overloads pin
// their inputs in the result; borrowed overloads retain their old lifetime rules.
// A static plan's transferred execution still borrows world/work/PMR: retain that
// root separately or keep the plan alive. NavigationSession retains its authority.
// A configuration snapshot is copied; later edits never mutate a live attempt.
// body() selects the host geometry/contact/physics definition via MovementWorld,
// not an implicit point/sphere substitute. Nonempty movements require host body
// validation; an empty result still needs exact observation at execution admission.
// Each domain selects an existing source builder, shared search and validation.
// No fake smoothing/steering/avoidance options for services not yet implemented.
// Setup-only preflight for callers that have not built geometry yet. Checks
// role keys, duplicate generations, transfer durations/revisions and input/scratch
// quotas using the same native selection calculations as composition(). Does
// not require geometry/sampler owners, retain choices, query the world or
// certify endpoints/frames/physics. Opening must still revalidate afterward.
[[nodiscard]] NavigationProblem checkNavigationSourceSelection(const NavigationConfiguration&,
                                                               const NavigationSourceComposition&,
                                                               WorkBudget&,
                                                               std::pmr::memory_resource&) noexcept;

class NavigationBuilder {
public:
    NavigationBuilder& body(MovementBody, MovementWorld&) noexcept;
    NavigationBuilder& body(MovementBody, std::shared_ptr<MovementWorld>) noexcept;
    NavigationBuilder& planning(std::shared_ptr<MovementWorld> snapshot) noexcept;
    // Captures the immutable snapshot, including a temporary configuration.
    NavigationBuilder& configuration(const NavigationConfiguration&) noexcept;
    NavigationBuilder& search(const SearchRegistry&) noexcept;
    NavigationBuilder& search(const IncrementalSearchRegistry&) noexcept;
    // Owned equivalents preserve the exclusive search-family selection.
    NavigationBuilder& search(std::shared_ptr<const SearchRegistry>) noexcept;
    NavigationBuilder& search(std::shared_ptr<const IncrementalSearchRegistry>) noexcept;
    // Add an explicit repair registry without replacing the static family.
    NavigationBuilder& repair(std::shared_ptr<const IncrementalSearchRegistry>) noexcept;
    // Shares owned inputs and copies spans under public setup caps. Borrowed
    // providers/registries/worlds are refused; inherited payloads are excluded.
    // Setup work is not retained; upstream outlives all contexts/requests.
    NavigationContextBuild
    capture(NavigationContextLimits, WorkBudget&, std::pmr::memory_resource&) const noexcept;
    // Stateless preference only. Requires configured steering, no source/body/
    // search selection or world callback. Never alters a plan or authority.
    SteeringEvaluation steer(const SteeringRegistry&,
                             std::span<const SteeringTerm>,
                             const MovementState&,
                             double interval,
                             WorkBudget&,
                             std::pmr::memory_resource&,
                             std::optional<SteeringEpoch> = {}) const noexcept;
    // A recipe binds one composition; a program selects from a fresh input table
    // or acquires the chosen observations through a synchronous data source.
    // Weighted terms/single inputs cannot bypass a program. No choice preserves
    // direct composition input. Selection never certifies physical feasibility.
    SteeringEvaluation composeSteering(const SteeringRegistry&,
                                       const SteeringRequest&,
                                       const MovementState&,
                                       double interval,
                                       WorkBudget&,
                                       std::pmr::memory_resource&,
                                       std::optional<SteeringEpoch> = {}) const noexcept;
    // Local motion from a fresh observation. Uses the configured body/world,
    // profile and the chosen model (which must be selected if a catalogue is
    // configured). Installs the existing owner in an EMPTY slot only on success.
    // The host retains world/program data, budget and upstream through execution.
    // Local avoidance requires the configured section and the matching input.
    // An optional boundary permit retains the authority at the endpoint.
    // The host verifies and maintains the bounded fallback through settlement.
    // No submission, guide edits or replacement of an active owner.
    SteeringExecutionBuild
    buildSteeringExecution(std::optional<MovementExecution>&,
                           SteeringMovementWorld&,
                           const std::shared_ptr<const MovementModel>&,
                           const SteeringRegistry&,
                           const SteeringRequest&,
                           const MovementObservation&,
                           double duration,
                           SourceRevision execution,
                           WorkBudget&,
                           std::pmr::memory_resource&,
                           const AvoidancePhaseInput* = nullptr,
                           std::optional<SourceRevision> boundary = {}) const;
    // Independent local input: no search settings or profile are fabricated.
    // Exclusive with configuration(); shares the same physical preparation and slot.
    SteeringExecutionBuild
    buildSteeringExecution(std::optional<MovementExecution>&,
                           const SteeringConfiguration&,
                           SteeringMovementWorld&,
                           const std::shared_ptr<const MovementModel>&,
                           const SteeringRegistry&,
                           const SteeringRequest&,
                           const MovementObservation&,
                           double duration,
                           SourceRevision execution,
                           WorkBudget&,
                           std::pmr::memory_resource&,
                           const AvoidancePhaseInput* = nullptr,
                           std::optional<SourceRevision> boundary = {}) const;
    // Select once on the observed state, then prepare exactly that phase
    // with the remaining work. Its refusal never starts a second phase.
    SteeringSelectedExecutionBuild
    buildSteeringExecution(std::optional<MovementExecution>&,
                           SteeringMovementWorld&,
                           const std::shared_ptr<const MovementModel>&,
                           const SteeringRegistry&,
                           const SteeringSelection&,
                           const MovementObservation&,
                           double duration,
                           SourceRevision execution,
                           WorkBudget&,
                           std::pmr::memory_resource&,
                           const AvoidancePhaseInput* = nullptr,
                           std::optional<SourceRevision> boundary = {}) const;
    // At a confirmed retained endpoint, prepare and propose exactly one
    // transition under the same configuration, work grant and authority.
    // No input is retained. Without a next boundary permit, the new phase
    // releases normally. Failed preparation leaves interruption to the host.
    SteeringExecutionContinuation
    continueSteeringExecution(MovementExecution&,
                              SteeringMovementWorld&,
                              const std::shared_ptr<const MovementModel>&,
                              const SteeringRegistry&,
                              const SteeringRequest&,
                              const MovementObservation&,
                              double duration,
                              const AvoidancePhaseInput* = nullptr,
                              std::optional<SourceRevision> boundary = {}) const;
    SteeringExecutionContinuation
    continueSteeringExecution(MovementExecution&,
                              const SteeringConfiguration&,
                              SteeringMovementWorld&,
                              const std::shared_ptr<const MovementModel>&,
                              const SteeringRegistry&,
                              const SteeringRequest&,
                              const MovementObservation&,
                              double duration,
                              const AvoidancePhaseInput* = nullptr,
                              std::optional<SourceRevision> boundary = {}) const;
    // Explicit proposal transformation before admission. Requires current body/
    // world and configured smoothing. No mutation of input/search or authority.
    SmoothingPreparation smooth(const SmoothingRegistry&,
                                const MovementSequence&,
                                SmoothingPermissions,
                                MovementEndpointQueries*,
                                SourceRevision,
                                WorkBudget&,
                                std::pmr::memory_resource&) const;
    // Choices configure GENERATED Ground/Volume sources. Combining this with
    // source() is invalid, including an explicit empty span, in either order.
    // Also exclusive with a configuration that resolves movements, even empty.
    NavigationBuilder& movements(std::span<const MovementChoice>) noexcept;
    NavigationBuilder& ground(const GroundMesh&,
                              GroundStateSampler&,
                              GroundMovementSettings,
                              GroundMovementLimits) noexcept;
    NavigationBuilder& ground(std::shared_ptr<const GroundMesh>,
                              std::shared_ptr<GroundStateSampler>,
                              GroundMovementSettings,
                              GroundMovementLimits) noexcept;
    NavigationBuilder&
    volume(const Volume&, std::span<const VolumeMovementVariant>, VolumeMovementLimits) noexcept;
    NavigationBuilder& volume(std::shared_ptr<const Volume>,
                              std::span<const VolumeMovementVariant>,
                              VolumeMovementLimits) noexcept;
    // Generated composition, resolved against the effective movement profile.
    // Exclusive with ground/volume/source and explicit movements(). Endpoints
    // use input.initialDomain/terminalDomain frames, output uses common frame.
    NavigationBuilder& composition(const NavigationSourceComposition&) noexcept;
    // Advanced sources own their transitions/models and are not reconfigured.
    // Resolved movement profiles require an application contract not supplied
    // by these source overloads; builds report unsupported before callbacks.
    NavigationBuilder& source(MovementSource&, SearchState initial, SearchState terminal) noexcept;
    NavigationBuilder&
    source(std::shared_ptr<MovementSource>, SearchState initial, SearchState terminal) noexcept;
    NavigationBuild build(MovementState initial,
                          MovementState terminal,
                          SourceRevision,
                          WorkBudget&,
                          std::pmr::memory_resource&) const;
    // Open a complete request for the body selected by this builder. The
    // existing plan owns preparation and admission; opening applies no command.
    NavigationBuild
    open(const AgentPlanRequest&, SourceRevision, WorkBudget&, std::pmr::memory_resource&) const;
    // Generated Ground, Volume or joined source. Candidate states are exact
    // in their domain frame. No candidates or an explicit goal are invalid.
    [[nodiscard]] NavigationDestinationBuild rank(const AgentPlanRequest&,
                                                  std::span<const NavigationDestination>,
                                                  SourceRevision,
                                                  WorkBudget&,
                                                  std::pmr::memory_resource&) const;
    // Same owned request, incremental terminal. Selects the profile repair
    // snapshot (or an already incremental primary). No implicit registry,
    // planning snapshot, budget renewal, search advance or authority admission.
    NavigationSessionBuild openSession(const AgentPlanRequest&,
                                       NavigationSessionRevisions,
                                       WorkBudget&,
                                       std::pmr::memory_resource&) const;
    // Consumes a loaded window and takes its canonical endpoints. Configure
    // body, world, static search and profile; the window selects the source.
    // The regional lease moves with admission to MovementExecution.
    NavigationBuild
    buildRegional(RegionalMovementWindow, WorkBudget&, std::pmr::memory_resource&) const;
    // Load an already resolved step. A stopped origin is checked before
    // acquiring any region. The caller owns the abstract guide and its goal.
    NavigationBuild buildRegional(RegionalMovementProvider&,
                                  const RegionalMovementRequest&,
                                  std::size_t maximumLoadBytes,
                                  WorkBudget&,
                                  std::pmr::memory_resource&,
                                  RegionalMovementStatistics&,
                                  const RegionalStopOrigin* = nullptr) const;
    // The missing region is set only when its provider reports absent detail
    // under the same world revision. It carries no movement permission.
    NavigationBuild buildRegional(RegionalMovementProvider&,
                                  const RegionalMovementRequest&,
                                  std::size_t maximumLoadBytes,
                                  WorkBudget&,
                                  std::pmr::memory_resource&,
                                  RegionalMovementStatistics&,
                                  const RegionalStopOrigin*,
                                  std::optional<SourceRevision>& missingRegion) const;
    // Resolve and load one selected step, then build the existing physical
    // plan. Use the same body/world and cumulative grant as the repair view.
    // With a stopped departure, index must be zero. The first plan binds a
    // fresh host admission to the observed stop and a distinct execution ID.
    // When supplied, windowMemory backs the lease and outlives its last owner.
    // The primary resource still serves lookup and the physical search/plan.
    // No search advance, exclusion, retry or actuation is implicit.
    [[nodiscard]] RegionalRouteRefinement
    refineRegional(RegionalRouteRepair&,
                   const SearchReport&,
                   std::span<const SearchPathStep>,
                   std::size_t index,
                   RegionalMovementProvider&,
                   SourceRevision windowRevision,
                   RegionalRefinementLimits,
                   std::pmr::memory_resource&,
                   const RegionalStoppedDeparture* = nullptr,
                   std::pmr::memory_resource* windowMemory = nullptr,
                   RegionalMovementStatistics* windowStatistics = nullptr) const;
    // Requires real owners for current world, snapshot and retained native/source
    // inputs. No default quotas/registry fallback. Common/profile config is copied.
    NavigationSessionBuild buildSession(MovementState initial,
                                        MovementState terminal,
                                        NavigationSessionRevisions,
                                        WorkBudget&,
                                        std::pmr::memory_resource&) const;

private:
    friend class NavigationDestinationRanking;
    struct AgentScope;
    struct PreparedSource;
    struct RankedEndpoints;
    struct RankedOpening;
    PreparedSource prepareSource(MovementState,
                                 MovementState,
                                 SourceRevision,
                                 WorkBudget&,
                                 std::pmr::memory_resource&,
                                 const RankedEndpoints* = nullptr,
                                 bool allowPartial = false) const;
    NavigationDestinationBuild rankPrepared(MovementState,
                                            std::span<const NavigationDestination>,
                                            SourceRevision,
                                            WorkBudget&,
                                            std::pmr::memory_resource&) const;

    NavigationBuilder& selectSearch(const SearchRegistry*,
                                    const IncrementalSearchRegistry*,
                                    std::shared_ptr<const SearchRegistry>,
                                    std::shared_ptr<const IncrementalSearchRegistry>) noexcept;
    struct PreparedSteeringPhase {
        std::shared_ptr<const MovementModel> model;
        std::optional<MovementCandidate> candidate{};
        std::optional<SourceRevision> coordination{};
    };
    std::optional<SteeringConfiguration> steeringConfiguration() const;
    SteeringExecutionBuild buildSteeringExecutionImpl(std::optional<MovementExecution>&,
                                                      const SteeringConfiguration*,
                                                      const NavigationConfiguration*,
                                                      SteeringMovementWorld&,
                                                      const std::shared_ptr<const MovementModel>&,
                                                      const SteeringRegistry&,
                                                      const SteeringRequest&,
                                                      const MovementObservation&,
                                                      double duration,
                                                      SourceRevision execution,
                                                      WorkBudget&,
                                                      std::pmr::memory_resource&,
                                                      const AvoidancePhaseInput*,
                                                      std::optional<SourceRevision> boundary) const;
    SteeringExecutionContinuation
    continueSteeringExecutionImpl(MovementExecution&,
                                  const SteeringConfiguration*,
                                  const NavigationConfiguration*,
                                  SteeringMovementWorld&,
                                  const std::shared_ptr<const MovementModel>&,
                                  const SteeringRegistry&,
                                  const SteeringRequest&,
                                  const MovementObservation&,
                                  double duration,
                                  const AvoidancePhaseInput*,
                                  std::optional<SourceRevision> boundary) const;
    SteeringExecutionBuild prepareSteeringPhase(PreparedSteeringPhase&,
                                                const SteeringConfiguration*,
                                                const NavigationConfiguration*,
                                                SteeringMovementWorld&,
                                                const SteeringRegistry&,
                                                const SteeringRequest&,
                                                const MovementObservation&,
                                                double,
                                                WorkBudget&,
                                                std::pmr::memory_resource&,
                                                const AvoidancePhaseInput*,
                                                std::optional<SourceRevision>) const;
    struct StoppedDeparture {
        MovementObservation observation;
        SourceRevision previousExecution;
        std::shared_ptr<const MovementModel> connectorModel;
        double connectorDuration{};
    };
    NavigationProblem checkRegionalStop(const RegionalStopOrigin&,
                                        SourceRevision worldRevision,
                                        WorkBudget&,
                                        StoppedDeparture&) const noexcept;
    NavigationSessionBuild buildSessionImpl(MovementState,
                                            MovementState,
                                            NavigationSessionRevisions,
                                            WorkBudget&,
                                            std::pmr::memory_resource&,
                                            const StoppedDeparture*) const;
    NavigationBuild buildStatic(MovementState initial,
                                MovementState terminal,
                                SourceRevision,
                                WorkBudget&,
                                std::pmr::memory_resource&,
                                std::optional<RegionalMovementWindow>,
                                const StoppedDeparture* = nullptr,
                                const RankedOpening* = nullptr) const;
    SteeringEvaluation evaluateSteering(const SteeringRegistry&,
                                        std::span<const SteeringTerm>,
                                        const SteeringRequest*,
                                        const MovementState&,
                                        double,
                                        WorkBudget&,
                                        std::pmr::memory_resource&,
                                        std::optional<SteeringEpoch>) const noexcept;
    bool configuring() noexcept {
        if (!busy_)
            return true;
        fault_ = true;
        return false;
    }
    struct GroundInput {
        const GroundMesh* mesh;
        GroundStateSampler* sampler;
        GroundMovementSettings settings;
        GroundMovementLimits limits;
    };
    struct VolumeInput {
        const Volume* volume;
        std::span<const VolumeMovementVariant> variants;
        VolumeMovementLimits limits;
    };
    struct SourceInput {
        MovementSource* source;
        SearchState initial, terminal;
    };
    MovementWorld* world_{};
    std::optional<MovementBody> body_;
    std::optional<NavigationConfiguration> configuration_;
    const SearchRegistry* search_{};
    std::span<const MovementChoice> choices_;
    bool movementsSelected_{};
    std::optional<GroundInput> ground_;
    std::optional<VolumeInput> volume_;
    std::optional<SourceInput> source_;
    std::optional<NavigationSourceComposition> composition_;
    std::shared_ptr<MovementWorld> worldOwner_, snapshot_;
    std::shared_ptr<const GroundMesh> meshOwner_;
    std::shared_ptr<GroundStateSampler> samplerOwner_;
    std::shared_ptr<const Volume> volumeOwner_;
    std::shared_ptr<MovementSource> sourceOwner_;
    const IncrementalSearchRegistry* incremental_{};
    std::shared_ptr<const SearchRegistry> searchOwner_;
    std::shared_ptr<const IncrementalSearchRegistry> incrementalOwner_;
    mutable bool busy_{}, fault_{};
};
} // namespace rgn
