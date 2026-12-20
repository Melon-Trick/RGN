// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/movement/engagement.h>
#include <rgn/navigation/domain.h>
#include <rgn/navigation/steering_execution.h>
#include <rgn/planning/regional_movement.h>
#include <memory>

namespace rgn {
struct AvoidancePhaseInput;
struct MovementPhasePermit;
enum class ExecutionPhase {
    ready,
    active,
    awaitingReceipt,
    needsInterruption,
    completed,
    interrupted,
    failed
};
enum class ExecutionAuthority {
    notOwned,
    owned,
    unknown
};
enum class ExecutionIssue {
    none,
    invalidSettings,
    invalidInput,
    staleObservation,
    deviation,
    ownership,
    outcomeUnknown,
    invalidReceipt,
    movementFailure,
    declined
};
struct ExecutionProblem {
    ExecutionIssue issue{ExecutionIssue::none};
    MovementStatus movement{MovementStatus::ready}; // Preserves nested sampling/refusal cause.
    MovementRefusal refusal{MovementRefusal::none};
};
// Continuations are intents AFTER an observed stop, never new grants or
// permission to wait while moving. Replanning needs explicit canonical inputs.
enum class RecoveryContinuation {
    stop,
    replan,
    waitForObservation
};
struct RecoveryDeviationLimits {
    // World distance and world distance/second, independently of measurement
    // tolerances. Both inclusive, finite and nonnegative; zero means exact.
    double maximumPositionError, maximumVelocityError;
    [[nodiscard]] bool contains(const MovementState& observed,
                                const MovementState& expected) const noexcept;
};
struct NavigationRecoverySettings {
    // Absence disables ordinary guide bridges for this explicit policy.
    // Presence only permits an attempt at a supported physical junction.
    std::optional<RecoveryDeviationLimits> rejoin;
    RecoveryContinuation afterDeviation, afterStaleInput;
    bool rejoinDuringPhase{}; // Explicit opt-in; model, policy and target must also permit it.
    [[nodiscard]] bool valid() const noexcept;
};
enum class RecoveryAction {
    rejoinPath,
    stop,
    stopThenReplan,
    waitForObservation
};
struct ExecutionRecoveryReport {
    RecoveryAction action;
    // Only the existing applied interruption receipt establishes this proof.
    // An unknown command, lost owner or unowned observation is insufficient.
    bool stopObserved;
};
struct MovementPhaseContext {
    const MovementSequence& guide;
    const MovementObservation& observation;
    std::size_t phase;
    // Structural events/final endpoint cannot change. Further semantic
    // permissions (models/mandatory junctions) belong to the trusted host policy.
    bool adjustableVelocity;
    const AvoidancePhaseInput* avoidance{};
    bool adjustableSteeringPose{};
};
struct MovementPhaseTarget {
    MovementEndpointResult endpoint;
    double maximumCost;
    std::optional<SourceRevision> coordination{};
    std::optional<SteeringPhaseTarget> steering{};
};
struct GuideRecoveryLimits {
    std::size_t maximumPhases;
    double maximumCost;
};
// A trusted admission policy, not an actuator/controller. Return the guide's
// endpoint, possibly with a different velocity, and an explicit finite cost cap.
// Point/support/body/duration and event semantics remain immutable. A typed
// steering target can change orientation at an adjustable junction only if
// the policy permits it. Semantic fences remain the policy's responsibility.
// A fixed impulse event is still resolved by its model from the actual initial
// state, under the existing observation tolerances and whole-body validation.
// The owner ALWAYS physically prepares the result. Same inputs/epochs imply
// reproducible output; no retained context, effects or shared agent history.
// Callback scratch and work are cumulative/bounded, owner-thread/non-reentrant.
// Retained programs/PMR/closure inputs outlive execution, including pending receipts.
class MovementPhasePolicy {
public:
    virtual ~MovementPhasePolicy() = default;
    virtual SourceRevision revision() const noexcept = 0;
    virtual SourceRevision inputRevision() const noexcept = 0;
    virtual MovementPhaseTarget target(const MovementPhaseContext&, WorkContext&) const = 0;
    // An opt-in for bounded recovery over ordinary phases. The index is the
    // phase entered at a junction, including the first phase of the bridge.
    virtual std::optional<GuideRecoveryLimits> guideRecovery() const noexcept {
        return {};
    }
    virtual MovementStatus
    permitRecovery(const MovementSequence&, std::size_t, WorkBudget&) const noexcept {
        return MovementStatus::unsupported;
    }
    // Same phase/endpoint, no crossed junction. Does not grant target support.
    virtual MovementStatus
    permitRetarget(const MovementSequence&, std::size_t, WorkBudget&) const noexcept {
        return MovementStatus::unsupported;
    }
    // Additional whole-phase admission after the world's own check. Borrows
    // the already prepared trajectory and the same bounded physical context.
    // Applies to locked phases as well. No actuation or retained references.
    virtual MovementBodyCheck validatePrepared(const MovementPhaseContext&,
                                               const MovementCandidate& candidate,
                                               MovementTrajectory&,
                                               WorkContext&) const {
        return {MovementStatus::ready,
                MovementRefusal::none,
                MovementCoverage::wholeMovement,
                candidate.sourceRevision()};
    }
};
struct MovementPhasePolicyReport {
    SourceRevision revision;
    std::size_t phase;
    MovementStatus status;
    bool targetChanged;
    // Work includes physical preparation; peakBytes is callback scratch only.
    std::uint64_t work;
    std::size_t peakBytes;
};
struct ExecutionReport {
    ExecutionPhase phase;
    ExecutionAuthority authority;
    ExecutionProblem problem;
    double elapsed;
    bool interruptionRequested;
    std::uint64_t work;
    std::size_t peakSamplingBytes;
    std::size_t movementIndex;
    double movementElapsed;
    std::size_t peakPreparationBytes;
    std::optional<MovementPhasePolicyReport>
        policy; // last preparation, not an applied-effect certificate
    bool recoveryNeeded{};
    // Decision, not a bridge/path/admission certificate. Rejoin is cleared when
    // its transition is applied; stop continuations survive their stop receipt.
    std::optional<ExecutionRecoveryReport> recovery{};
};
enum class ExecutionEvent {
    none,
    commandReady,
    awaitingReceipt,
    began,
    advanced,
    completed,
    interruptionRequested,
    interrupted,
    declined,
    failed,
    ignored
};
struct ExecutionUpdate {
    ExecutionEvent event;
    ExecutionReport report;
};
enum class MovementCommandKind {
    begin,
    advance,
    interrupt,
    transition,
    retarget
};
class MovementExecution;
class NavigationPlan;
// Immutable, bounded value. The host may retain a copy while applying/reconciling
// this command, keeping its model alive. Referenced host program data and source
// still have explicit lifetimes. No per-command virtual object/heap allocation.
class MovementCommand {
public:
    SourceRevision execution() const noexcept {
        return execution_;
    }
    std::uint64_t sequence() const noexcept {
        return sequence_;
    }
    MovementCommandKind kind() const noexcept {
        return kind_;
    }
    const MovementObservation& before() const noexcept {
        return before_;
    }
    const MovementCandidate& candidate() const noexcept {
        return candidate_;
    }
    const std::shared_ptr<const MovementModel>& model() const noexcept {
        return model_;
    }
    double begin() const noexcept {
        return begin_;
    }
    double end() const noexcept {
        return end_;
    }
    std::optional<SourceRevision> coordination() const noexcept {
        return coordination_;
    }
    std::optional<SourceRevision> regionalRevision() const noexcept {
        return regionalRevision_;
    }
    std::optional<SourceRevision> regionalContinuation() const noexcept {
        return regionalContinuation_;
    }
    std::optional<SourceRevision> steeringBoundary() const noexcept {
        return steeringBoundary_;
    }
    bool phaseFinal() const noexcept {
        return kind_ == MovementCommandKind::advance && end_ == candidate_.request().duration;
    }
    bool releasesAtPhaseEnd() const noexcept {
        return release_;
    }
    bool final() const noexcept {
        return phaseFinal() && release_;
    }

private:
    friend class MovementExecution;
    MovementCommand(SourceRevision execution,
                    std::uint64_t sequence,
                    MovementCommandKind kind,
                    MovementObservation before,
                    MovementCandidate candidate,
                    std::shared_ptr<const MovementModel> model,
                    double begin,
                    double end,
                    bool release,
                    std::optional<SourceRevision> coordination,
                    std::optional<SourceRevision> regionalRevision,
                    std::optional<SourceRevision> regionalContinuation,
                    std::optional<SourceRevision> steeringBoundary)
        : execution_(execution), sequence_(sequence), kind_(kind), before_(before),
          candidate_(candidate), model_(std::move(model)), begin_(begin), end_(end),
          release_(release), coordination_(coordination), regionalRevision_(regionalRevision),
          regionalContinuation_(regionalContinuation), steeringBoundary_(steeringBoundary) {}
    SourceRevision execution_;
    std::uint64_t sequence_;
    MovementCommandKind kind_;
    MovementObservation before_;
    MovementCandidate candidate_;
    std::shared_ptr<const MovementModel> model_;
    double begin_, end_;
    bool release_;
    std::optional<SourceRevision> coordination_;
    std::optional<SourceRevision> regionalRevision_;
    std::optional<SourceRevision> regionalContinuation_;
    std::optional<SourceRevision> steeringBoundary_;
};
enum class ExecutionReceiptStatus {
    applied,
    declined,
    unknown
};
struct ExecutionReceipt {
    SourceRevision execution;
    std::uint64_t sequence;
    ExecutionReceiptStatus status;
    ExecutionProblem problem;
    std::optional<MovementObservation> observation;
    // An applied coordinated command must echo the checked phase permit.
    std::optional<SourceRevision> coordination{};
    // Applied regional motion echoes the revision atomically checked by the host.
    std::optional<SourceRevision> regionalRevision{};
    // Applied frontier/transition commands echo the atomically checked permit.
    std::optional<SourceRevision> regionalContinuation{};
    // Echo only after applying the local boundary permit in the host transaction.
    std::optional<SourceRevision> steeringBoundary{};
};
struct ExecutionProposal {
    ExecutionUpdate update;
    std::optional<MovementCommand> command;
};
struct RegionalExecutionFrontier {
    SourceRevision permit;
    bool recoveryNeeded;
};
struct MovementExecutionSettings {
    MovementExecutionSettings(double positionError,
                              double velocityError,
                              double timeError,
                              double maximumStep,
                              std::size_t samplingBytes) noexcept
        : positionTolerance(positionError), velocityTolerance(velocityError),
          timeTolerance(timeError), maximumStep(maximumStep), maximumSamplingBytes(samplingBytes) {}
    double positionTolerance, velocityTolerance, timeTolerance, maximumStep;
    std::size_t maximumSamplingBytes;
    // Absence preserves the existing bounded guide-recovery contract.
    std::optional<NavigationRecoverySettings> recovery{};
};
// Host boundary, synchronous calls with optional asynchronous outcome. submit
// atomically checks owner, observation version, source/model and command order
// before starting effects. It NEVER re-applies a duplicate. Uncached outcomes
// are unknown. Ordered declined commands consume their sequence, not body effects.
// Unknown is not proof of no effects. Retained receipts/commands are bounded.
// Interrupt addresses this execution's grant using current physical state: it
// need not trust an old environment/version. Applied interrupt means physically
// completed interruption and released control; before then return unknown.
// Applied can include a problem AFTER effects; declined promises no NEW effects.
// Physics/actuation use the HOST's explicit budget, independent of navigation
// credits. Dropping a kernel session is not a physical stop or grant release.
// phaseFinal() completes current contact/impulse effects; final() also releases
// control. At an intermediate endpoint keep control, even with nonzero velocity.
// transition is admitted under that SAME owner only after the previous endpoint;
// validate/initialize its candidate atomically before applying initial effects.
// A declined transition preserves prior control/state. No release/reacquire gap.
// retarget is a separate opt-in operation during a phase: begin is the old
// elapsed time, end is zero in the replacement. Keep the same owner/model/body,
// full terminal state and remaining duration. Admit from before's exact state
// and validate permitsRetarget. No repeated initial events. Unsupported targets
// decline before effects; unknown outcomes retain the command for reconciliation.
// Coordinated commands require a host permit check within the physical effect
// transaction. An unsupported host declines before effects. Do not let an
// interruption invalidate a live protection. An applied receipt echoes the
// command's permit only after the host enforced it.
// Regional motion also requires the current window revision in that transaction.
// Decline before effects if the host cannot check it. Interrupt has no regional
// revision requirement and still uses the current physical stop contract.
// A regionalContinuation permit binds both window revisions, the full frontier
// state, this body/grant and a physically admissible fallback from the frontier.
// Atomically check that permit before effects, echo it when applied, and keep
// the fallback available until the new movement or interruption is applied.
// A renewed permit authorizes a transition from the actual observed frontier.
// Check the renewed proof and the exact pre-command observation atomically;
// keep applicable braking protection if the transition is declined or unknown.
// A successor can be staged after begin. The actual final advance determines
// whether the grant releases. Unsupported hosts decline before effects.
// A steeringBoundary permit protects a local phase's retained endpoint.
// Check it before effects, including when entering a new local phase. Keep
// the outgoing fallback valid until the transition or stop actually settles.
// If no transition arrives before the host's deadline, the host owns the
// safe fallback and its physical outcome. A missing command is not a stop.
// At phaseFinal, settle the current coordination permit even when final()
// is false. The local boundary and the neighbor commitments are independent.
class MovementCommandTarget {
public:
    virtual ~MovementCommandTarget() = default;
    virtual MovementObservation observe(MovementBody, WorkContext&) = 0;
    virtual ExecutionReceipt submit(const MovementCommand&, WorkContext&) = 0;
    virtual ExecutionReceipt
    reconcile(SourceRevision execution, std::uint64_t sequence, WorkContext&) = 0;
};
// Value state machine, single owner-thread, non-reentrant. One outstanding
// command; no implicit resubmission, replan, renewal, IO or host application.
// Model/world/program data, work and upstream outlive the session. Composition
// supplies a unique execution identity for this body. At begin the candidate's
// initial state must EXACTLY match observation: rebasing requires explicit fresh
// preparation. Successful phase receipts include contact/velocity changes;
// only the sequence's final receipt releases control. Prediction/time alone
// never establish completion. Report elapsed is global, movementElapsed local.
class MovementExecution {
    friend class AgentPlanRequest;
    friend class NavigationPlan;
    friend class NavigationPartialContinuation;
    struct PartialGoal {
        MovementState local, common;
        std::optional<NavigationSourceDomain> domain;
    };

public:
    // An optional admission binds the first command to the exact observation
    // version/time used by a local preparation. The candidate still defines
    // the initial state and the world still defines the live source revision.
    MovementExecution(std::shared_ptr<const MovementModel>,
                      MovementCandidate,
                      MovementWorld&,
                      MovementExecutionSettings,
                      SourceRevision execution,
                      WorkBudget&,
                      std::pmr::memory_resource&,
                      std::optional<MovementObservation> admission = {}) noexcept;
    // Takes ownership of prepared data, never adds a controller per phase.
    // Query metadata (when captured), world/work/upstream outlive this session.
    // Ordinary junctions prepare once from the observation. An opted-in
    // recovery may test bounded alternatives before issuing a command, using
    // the same cumulative credits. No retry of an issued command or state snap.
    MovementExecution(std::unique_ptr<MovementSequence>,
                      MovementWorld&,
                      const MovementEndpointQueries*,
                      MovementExecutionSettings,
                      MovementChecks junctionChecks,
                      SourceRevision execution,
                      WorkBudget&,
                      std::pmr::memory_resource&,
                      std::shared_ptr<const MovementPhasePolicy> = {},
                      std::optional<RegionalMovementWindow> = {},
                      std::optional<MovementObservation> stoppedDeparture = {},
                      std::shared_ptr<const PartialGoal> partialGoal = {}) noexcept;
    MovementExecution(const MovementExecution&) = delete;
    MovementExecution& operator=(const MovementExecution&) = delete;
    ExecutionReport report() const noexcept;
    SourceRevision executionRevision() const noexcept {
        return execution_;
    }
    // Actual observation confirmed at the requested destination. A completed
    // partial prefix supplies a NavigationPartialContinuation instead.
    std::optional<MovementObservation> arrival() const noexcept;
    // Only an applied interruption with a confirmed release proves a stop.
    std::optional<MovementObservation> stopped() const noexcept;
    std::optional<MovementEngagement> engagement() const noexcept;
    // Combined PMR residence of current and staged windows. Use the remaining
    // allowance when loading a successor. Guides and scratch have own quotas.
    std::size_t regionalResidentBytes() const noexcept;
    // A settled last phase with a staged successor. recoveryNeeded reflects
    // the last receipt; a fresher observation may still require renewal.
    std::optional<RegionalExecutionFrontier> regionalFrontier() const noexcept;
    // The exact observation settled by the final receipt of a retained phase.
    // O(1), no allocation, work debit or host callback.
    std::optional<MovementObservation> steeringFrontier() const noexcept;
    // A fresh avoidance input can be supplied at a phase boundary. The same
    // borrow reaches target selection and validation. Active commands do not
    // retain it or change their admitted trajectory.
    ExecutionProposal
    propose(const MovementObservation&, double requestedStep, const AvoidancePhaseInput* = nullptr);
    // From a confirmed regional frontier, submit a fresh host permit for a
    // deviated observation. The owner re-prepares the first incoming phase
    // under its existing grant, preserving the remaining guide and its clock.
    // Call ordinary propose() to request interruption when renewal is unavailable.
    ExecutionProposal proposeRegionalContinuation(const MovementObservation&,
                                                  SourceRevision renewedPermit);
    // A staged coordinated transfer requires this explicit proposal. The
    // incoming phase keeps the coordination stamp through its advances.
    // The host verifies the live peer proof against the exact prepared
    // command and commits both permits before effects. No peers are retained
    // here. A deviated frontier also requires a new regional permit.
    ExecutionProposal
    proposeCoordinatedRegionalContinuation(const MovementObservation&,
                                           const MovementPhasePermit&,
                                           std::optional<SourceRevision> renewedPermit = {});
    ExecutionUpdate acknowledge(const ExecutionReceipt&);
    // O(1), no callback/allocation/credit: protocol cancellation, like search
    // cancel(). Actual stopping remains pending under the host's physics budget.
    // An unstarted cancelled region is retired on the next outer execution
    // operation or when the caller destroys this execution.
    ExecutionUpdate requestInterruption() noexcept;
    const std::optional<MovementCommand>& pending() const noexcept {
        return pending_;
    }

private:
    friend class NavigationBuilder;
    struct Leave {
        MovementExecution& owner;
        ~Leave();
    };
    bool validSettings() const noexcept;
    ExecutionProblem coherent() const noexcept;
    ExecutionProblem admit();
    ExecutionProblem validateSequence(const MovementSequence&,
                                      const RegionalMovementWindow*,
                                      const MovementState* stoppedDeparture = nullptr);
    MovementStatus stageRegional(std::unique_ptr<MovementSequence>&,
                                 std::optional<RegionalMovementWindow>&,
                                 const MovementWorld&,
                                 SourceRevision permit,
                                 std::size_t maximumRegionalBytes,
                                 bool coordinationRequired);
    bool matchesBoundary(const MovementObservation&, double elapsed) const noexcept;
    ExecutionProposal continueRegional(const MovementObservation&,
                                       std::optional<SourceRevision>,
                                       const MovementPhasePermit*);
    ExecutionProposal proposeRegionalTransition(const MovementObservation&,
                                                std::optional<SourceRevision> renewedPermit = {},
                                                const MovementPhasePermit* = nullptr);
    bool canRecover(const MovementObservation&, double elapsed) const noexcept;
    ExecutionProposal proposeRecovery(const MovementObservation&);
    bool
    canRetarget(const MovementObservation&, double elapsed, const MovementState&) const noexcept;
    ExecutionProposal proposeRetarget(const MovementObservation&);
    MovementPreparation preparePhase(std::size_t,
                                     const MovementObservation&,
                                     const AvoidancePhaseInput*,
                                     std::optional<SourceRevision>& coordination);
    ExecutionProblem compare(const MovementObservation&,
                             double elapsed,
                             bool terminal,
                             std::optional<MovementState>* reference = nullptr);
    ExecutionUpdate fail(ExecutionProblem) noexcept;
    ExecutionUpdate update(ExecutionEvent event) const noexcept {
        return {event, report()};
    }
    ExecutionProposal issue(MovementCommandKind, const MovementObservation&, double end);
    ExecutionProposal issue(MovementCommandKind,
                            const MovementObservation&,
                            double end,
                            std::shared_ptr<const MovementModel>,
                            MovementCandidate,
                            std::optional<SourceRevision>,
                            std::optional<SourceRevision> steeringBoundary = {},
                            std::optional<std::size_t> recoveryTarget = {});
    std::shared_ptr<const MovementModel> model_;
    std::optional<MovementCandidate> candidate_;
    std::unique_ptr<MovementSequence> movements_;
    const MovementEndpointQueries* queries_{};
    std::optional<MovementChecks> junctionChecks_;
    MovementWorld& world_;
    MovementExecutionSettings settings_;
    SourceRevision execution_;
    WorkBudget& work_;
    std::pmr::memory_resource& upstream_;
    std::optional<MovementCommand> pending_;
    std::optional<MovementObservation> observed_;
    ExecutionPhase phase_{ExecutionPhase::ready};
    ExecutionAuthority authority_{ExecutionAuthority::notOwned};
    ExecutionProblem problem_{};
    double elapsed_{}, startTime_{};
    std::uint64_t sequence_{};
    friend class CoordinationReplay;
    std::uint64_t coordinationIdentity() const noexcept;
    mutable std::uint64_t coordinationIdentity_{};
    std::size_t peakSamplingBytes_{};
    bool interruptRequested_{}, interruptIssued_{}, busy_{};
    std::size_t movementIndex_{}, peakPreparationBytes_{};
    double phaseBegin_{};
    bool admissionChecked_{}, phaseFinished_{};
    bool recoveryNeeded_{};
    std::optional<std::size_t> pendingRecovery_;
    std::optional<RecoveryAction> recoveryAction_;
    std::shared_ptr<const MovementPhasePolicy> policy_;
    SourceRevision policyRevision_{};
    std::optional<MovementPhasePolicyReport> policyReport_;
    std::optional<SourceRevision> coordination_;
    std::optional<SourceRevision> steeringBoundary_;
    SourceRevision steeringConfiguration_{};
    std::optional<RegionalMovementWindow> regional_;
    struct RegionalSuccessor {
        RegionalMovementWindow window;
        std::unique_ptr<MovementSequence> sequence;
        SourceRevision permit;
        bool coordinationRequired;
    };
    std::optional<RegionalSuccessor> successor_;
    double guideBegin_{};
    std::shared_ptr<const PartialGoal> partialGoal_;
};
} // namespace rgn
