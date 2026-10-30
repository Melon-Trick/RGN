#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/framework/memory/shared_budget_allocator.h>
#include <rgn/motion/control/arrival/controller.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/navigation_motion_schedule.h>
#include <rgn/motion/control/schedule/terminal_preview.h>
#include <rgn/motion/trajectory/motion_plan.h>
#include <rgn/navigation/foundation/navigation_domain.h>
#include <rgn/planning/coordination/navigation_arrival_layout.h>
#include <rgn/planning/coordination/navigation_rested_arrivals.h>
#include <rgn/planning/core/navigation_path.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/core/query_interruption.h>
#include <rgn/world/geometry/trajectory_constraint.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <new>
#include <optional>
#include <span>
#include <stdexcept>
#include <type_traits>
#include <utility>

#include <rgn_editor/actors/behavior/behavior.h>
#include <rgn_editor/actors/definition.h>
#include <rgn_editor/actors/runtime/actor_state.h>
#include <rgn_editor/coordination/arrival/placement.h>
#include <rgn_editor/coordination/arrival/rested_retarget.h>
#include <rgn_editor/scene/document.h>

#include "plan_preparation.h"
#include "recovery_policy.h"

namespace rgn_editor {
namespace {
using namespace rgn;
using Proposal = NavigationRestedArrivalStatus;
Proposal refusalStatus(PathStatus value) noexcept {
    switch (value) {
        case PathStatus::budgetExceeded:
            return Proposal::budgetExceeded;
        case PathStatus::cancelled:
            return Proposal::cancelled;
        case PathStatus::timedOut:
            return Proposal::timedOut;
        case PathStatus::invalidRequest:
            return Proposal::denied;
        default:
            return Proposal::unavailable;
    }
}
bool pending(const ActorState& actor) noexcept {
    return !actor.arrived && !actor.parked;
}
bool authorized(const ActorState& actor, const ActorDefinition& definition) {
    const auto& policies = definition.query.policies;
    return actor.runnable && actor.arrivalSubset && actor.targets.size() == 1
           && definition.behavior.kind == BehaviorKind::once && definition.behavior.points.empty()
           && definition.navigationDomain == navigation_domains::ground && actor.groundProvider
           && !actor.actions && !actor.model && !actor.reservation && !definition.traffic.enabled
           && !policies.generic && !policies.queryFilter && !policies.heuristicCalculator
           && !policies.traversalCostCalculator;
}
using Source = arrival_detail::RecoverySource;
using Prepared = arrival_detail::PreparedArrivalPlan;
void publish(ActorState& actor, Prepared& work, bool endpoint) noexcept {
    static_assert(std::is_nothrow_swappable_v<MovementController>);
    static_assert(std::is_nothrow_swappable_v<decltype(work.identifiers)>);
    using std::swap;
    swap(actor.controller, *work.controller);
    swap(actor.endpointControllerStorage, work.identifiers);
    swap(actor.preview, work.preview);
    actor.arrivalSubset = work.subset;
    ++actor.routeRevision;
    if (endpoint)
        actor.restedRetargeted = true;
    else
        actor.stationaryGuided = true;
    // No position, movement command, parked/arrived flag or requested target changes here.
    // The query route remains source evidence; preview renders the actual replacement plan.
}
class NativeRestedArrivalRetarget final : public IRestedArrivalRetarget {
public:
    NativeRestedArrivalRetarget(const ArrivalPlacementPolicy& policy,
                                const arrival_detail::IArrivalPlanPreparation& preparation,
                                const arrival_detail::IArrivalRecoveryPolicy& recovery)
        : recovery_(recovery), preparation_(preparation), permission_(recovery.permission()),
          maximumAgents_(policy.maximumAgents),
          budget_(std::make_shared<RetainedMemoryBudget>(policy.maximumPreparationBytes)),
          sources_(foundation_detail::SharedBudgetAllocator<Source>(budget_.get())) {}
    void update(const Document&, std::span<ActorState>, float timeStep, bool current) override;
    [[nodiscard]] const RestedRetargetAudit& audit() const noexcept override {
        return audit_;
    }

private:
    [[nodiscard]] bool begin(const Document&, std::span<ActorState>, float timeStep);
    [[nodiscard]] PathStatus capture(const Document&, std::span<const ActorState>);
    [[nodiscard]] PathStatus currentSources(const Document&, std::span<const ActorState>) const;
    [[nodiscard]] PathStatus currentSource(const Document&, const ActorState&, const Source&) const;
    [[nodiscard]] PathStatus executionStatus(const Document&) const noexcept;
    [[nodiscard]] PathStatus
    previewBraking(const Document&, std::span<const ActorState>, float timeStep);
    [[nodiscard]] bool sameRestState(std::span<const ActorState>) const noexcept;
    [[nodiscard]] PathStatus prepare(const Document&,
                                     std::span<const ActorState>,
                                     std::span<const NavigationArrivalSubset>,
                                     arrival_detail::ArrivalForecastWork&,
                                     foundation_detail::SharedBudgetVector<Prepared>&);
    void advance(const Document&, std::span<ActorState>, float timeStep, bool current);
    void finish(const Document&, std::span<ActorState>, float timeStep, bool current);
    void releaseBraking(std::span<ActorState>) noexcept;
    void releaseSources() noexcept {
        foundation_detail::SharedBudgetVector<Source> empty{
            foundation_detail::SharedBudgetAllocator<Source>(budget_.get())};
        sources_.swap(empty);
    }
    void refuse(std::span<ActorState>, PathStatus, Proposal);
    void observePeak() noexcept {
        audit_.peakPreparationBytes = std::max(audit_.peakPreparationBytes, budget_->used());
    }
    [[nodiscard]] bool permitted(const ArrivalPlacementPolicy& policy) const noexcept {
        return arrival_detail::IArrivalRecoveryPolicy::permitted(policy, permission_);
    }
    const arrival_detail::IArrivalRecoveryPolicy& recovery_;
    const arrival_detail::IArrivalPlanPreparation& preparation_;
    // O(1) identity capture/storage and O(1) live field checks, without a virtual
    // call at publication. Cache the selected field, never its value: the final
    // terrain stamp callback may revoke permission without a geometry revision.
    // Source/control oracles and prepared-payload retirement retain their costs.
    arrival_detail::IArrivalRecoveryPolicy::Permission permission_;
    std::size_t maximumAgents_;
    std::shared_ptr<RetainedMemoryBudget> budget_;
    foundation_detail::SharedBudgetVector<Source> sources_;
    RestedRetargetAudit audit_;
    std::uint64_t sceneRevision_{};
};
PathStatus NativeRestedArrivalRetarget::capture(const Document& document,
                                                std::span<const ActorState> actors) {
    if (actors.size() > maximumAgents_)
        return PathStatus::budgetExceeded;
    sources_.clear();
    sceneRevision_ = document.revision;
    sources_.reserve(actors.size());
    observePeak();
    for (std::size_t i = 0; i < actors.size(); ++i) {
        const auto& actor = actors[i];
        if (!document.actors[i].enabled || actor.targets.empty())
            continue;
        if (!authorized(actor, document.actors[i]) || !actor.observedMovement().valid())
            return PathStatus::invalidRequest;
        const auto* livePlan = actor.controller.motionPlan();
        if (!livePlan)
            return PathStatus::invalidRequest;
        const auto plan = *livePlan;
        Source source;
        source.index = i;
        source.revision = actor.routeRevision;
        source.path = plan.sharedPath();
        source.constraint = plan.constraint();
        source.clearance = plan.clearanceRadius();
        source.subset = *actor.arrivalSubset;
        source.originalGoal = actor.targets.front();
        source.originalTolerance = document.actors[i].controller.effectiveArrivalTolerance();
        source.wasBraking = actor.controller.isBraking();
        source.ownsBrake = pending(actor);
        if (!motion_detail::supportsFixedGroundArrivalPlan(plan))
            return PathStatus::invalidRequest;
        const auto stamp = plan.constraintStamp();
        if (!stamp || source.constraint->stamp() != *stamp)
            return PathStatus::staleVolume;
        source.stamp = *stamp;
        sources_.push_back(std::move(source));
    }
    return PathStatus::success;
}
PathStatus NativeRestedArrivalRetarget::currentSources(const Document& document,
                                                       std::span<const ActorState> actors) const {
    if (document.revision != sceneRevision_)
        return PathStatus::staleVolume;
    for (const auto& source : sources_)
        if (source.constraint->stamp() != source.stamp)
            return PathStatus::staleVolume;
    // No support callback occurs after this read-set/control pass. A final oracle may
    // have changed an earlier source or scene revision; recheck plain identities last.
    if (document.revision != sceneRevision_)
        return PathStatus::staleVolume;
    for (const auto& source : sources_) {
        if (const auto status = currentSource(document, actors[source.index], source);
            status != PathStatus::success)
            return status;
    }
    return executionStatus(document);
}
PathStatus NativeRestedArrivalRetarget::currentSource(const Document& document,
                                                      const ActorState& actor,
                                                      const Source& source) const {
    if (const auto status =
            query_detail::interruptionStatus(document.actors[source.index].query.execution);
        status != PathStatus::success)
        return status;
    const auto* plan = actor.controller.motionPlan();
    if (!authorized(actor, document.actors[source.index]) || !plan
        || plan->sharedPath().get() != source.path.get() || actor.routeRevision != source.revision
        || actor.targets.size() != 1 || actor.targets.front() != source.originalGoal
        || !actor.arrivalSubset || actor.arrivalSubset->position != source.subset.position
        || actor.arrivalSubset->tolerance != source.subset.tolerance
        || (audit_.phase == RestedRetargetPhase::braking && source.ownsBrake
            && !actor.controller.isBraking())
        || plan->constraint() != source.constraint)
        return PathStatus::staleVolume;
    return PathStatus::success;
}
PathStatus NativeRestedArrivalRetarget::executionStatus(const Document& document) const noexcept {
    if (const auto status =
            query_detail::interruptionStatus(document.avoidanceIntents.settings.execution);
        status != PathStatus::success)
        return status;
    for (const auto& source : sources_)
        if (const auto status =
                query_detail::interruptionStatus(document.actors[source.index].query.execution);
            status != PathStatus::success)
            return status;
    return PathStatus::success;
}
PathStatus NativeRestedArrivalRetarget::previewBraking(const Document& document,
                                                       std::span<const ActorState> actors,
                                                       float timeStep) {
    std::size_t steps{};
    const auto maximum = document.avoidanceIntents.settings.maximumForecastSteps;
    for (const auto& source : sources_) {
        const auto& actor = actors[source.index];
        if (!pending(actor) || (actor.velocity == Vec3{} && actor.acceleration == Vec3{}))
            continue;
        if (steps >= maximum)
            return PathStatus::budgetExceeded;
        NavigationMotionScheduleSettings settings;
        // The preview requests no dwell/occupancy certificate. Its horizon is the
        // remaining user forecast-step quota, shared across this entire cohort.
        settings.brake().step(timeStep).steps(maximum - steps).hold(0);
        const auto result =
            motion_detail::previewTerminalMotion(actor.controller,
                                                 actor.observedMovement(),
                                                 settings,
                                                 *budget_,
                                                 document.actors[source.index].query.execution,
                                                 &document.avoidanceIntents.settings.execution);
        steps += result.steps;
        audit_.brakingForecastSteps += result.steps;
        audit_.peakPreparationBytes = std::max(audit_.peakPreparationBytes, result.peakBytes);
        if (result.status != PathStatus::success)
            return result.status;
        if (!recovery_.acceptsBrake(source, result.terminal.position))
            return PathStatus::noPath;
    }
    return currentSources(document, actors);
}
bool NativeRestedArrivalRetarget::sameRestState(std::span<const ActorState> actors) const noexcept {
    return std::ranges::all_of(sources_, [&](const Source& source) {
        const auto& actor = actors[source.index];
        return actor.position == source.restState.position
               && actor.velocity == source.restState.velocity
               && actor.acceleration == source.restState.acceleration
               && pending(actor) == source.restPending;
    });
}
PathStatus
NativeRestedArrivalRetarget::prepare(const Document& document,
                                     std::span<const ActorState> actors,
                                     std::span<const NavigationArrivalSubset> subsets,
                                     arrival_detail::ArrivalForecastWork& forecasts,
                                     foundation_detail::SharedBudgetVector<Prepared>& prepared) {
    const auto pendingCount = static_cast<std::size_t>(
        std::ranges::count_if(sources_, [](const Source& source) { return source.restPending; }));
    // n captured members, p pending: count immutable flags in O(n) and reserve p records
    // once, instead of reserving n large controller slots when p may be small. Staging
    // drops from O(n) to O(p); total preparation remains O(n+p+owned plan payload).
    // No host observations are reread, no vector growth overlaps publication, and
    // native fitting, identifier copies, allocators and retirement retain their costs.
    prepared.reserve(pendingCount);
    observePeak();
    for (std::size_t i = 0; i < sources_.size(); ++i) {
        const auto& source = sources_[i];
        const auto& actor = actors[source.index];
        if (!source.restPending)
            continue;
        if (const auto status = currentSource(document, actor, source);
            status != PathStatus::success)
            return status;
        Prepared work;
        const arrival_detail::ArrivalPlanInput input{source.index,
                                                     source.restState.position,
                                                     source.constraint,
                                                     source.clearance,
                                                     &document.actors[source.index],
                                                     &document.avoidanceIntents.settings.execution,
                                                     &forecasts};
        if (const auto status = preparation_.prepare(actor,
                                                     document.actors[source.index].controller,
                                                     input,
                                                     subsets[i],
                                                     work,
                                                     budget_,
                                                     audit_.peakPreparationBytes);
            status != PathStatus::success)
            return status;
        prepared.push_back(std::move(work));
    }
    return PathStatus::success;
}
void NativeRestedArrivalRetarget::releaseBraking(std::span<ActorState> actors) noexcept {
    if (audit_.phase != RestedRetargetPhase::braking)
        return;
    for (const auto& source : sources_) {
        if (!source.ownsBrake || source.index >= actors.size())
            continue;
        auto& actor = actors[source.index];
        const auto* plan = actor.controller.motionPlan();
        if (plan && plan->sharedPath().get() == source.path.get()
            && actor.routeRevision == source.revision)
            actor.controller.braking(source.wasBraking);
    }
}
void NativeRestedArrivalRetarget::refuse(std::span<ActorState> actors,
                                         PathStatus status,
                                         Proposal proposal) {
    releaseBraking(actors);
    releaseSources();
    audit_.phase = RestedRetargetPhase::idle;
    audit_.status = status;
    audit_.proposal = proposal;
}
void NativeRestedArrivalRetarget::finish(const Document& document,
                                         std::span<ActorState> actors,
                                         float timeStep,
                                         bool current) {
    for (auto& source : sources_) {
        source.restState = actors[source.index].observedMovement();
        source.restPending = pending(actors[source.index]);
    }
    foundation_detail::SharedBudgetVector<NavigationArrivalSubset> subsets{
        foundation_detail::SharedBudgetAllocator<NavigationArrivalSubset>(budget_.get())};
    subsets.resize(sources_.size());
    const auto proposal = recovery_.propose(document, actors, sources_, subsets, budget_);
    audit_.peakPreparationBytes = std::max(audit_.peakPreparationBytes, proposal.peakBytes);
    audit_.proposal = proposal.endpoint;
    if (proposal.status != PathStatus::success) {
        refuse(actors, proposal.status, proposal.endpoint);
        return;
    }
    foundation_detail::SharedBudgetVector<Prepared> prepared{
        foundation_detail::SharedBudgetAllocator<Prepared>(budget_.get())};
    arrival_detail::ArrivalForecastWork forecasts{
        timeStep,
        document.avoidanceIntents.settings.maximumForecastSteps,
        audit_.brakingForecastSteps};
    const auto preparedStatus = prepare(document, actors, subsets, forecasts, prepared);
    audit_.preparationForecastSteps += forecasts.steps - audit_.brakingForecastSteps;
    audit_.preparationModeAttempts += forecasts.attempts;
    audit_.lastPreparation = forecasts.last;
    if (const auto status = preparedStatus; status != PathStatus::success) {
        refuse(actors, status, refusalStatus(status));
        return;
    }
    const bool endpoint = recovery_.endpointReplacement();
    const auto status = currentSources(document, actors);
    if (!permitted(document.arrivalPlacement)
        || !preparation_.configurationCurrent(document.arrivalPlacement)) {
        refuse(actors, PathStatus::invalidRequest, Proposal::denied);
        return;
    }
    if (!current || status != PathStatus::success || !sameRestState(actors)) {
        refuse(actors,
               status != PathStatus::success ? status : PathStatus::staleVolume,
               Proposal::unavailable);
        return;
    }
    // n inspected scene actor slots, p pending replacements and P captured route points:
    // readiness/capture is O(n+P) once; subsequent source checks compare shared identities
    // in O(n), without rescanning P points per frame. Prepared storage is O(n+p), plus
    // admitted native plan/identifier payload. Publication is O(p) nonthrowing swaps;
    // it does not deallocate old controllers/previews or invoke any terrain callback.
    // Old payloads stay in prepared until EVERY swap completes; their reclamation cost R
    // is paid afterwards. Preparation/certification/allocators/callbacks have separate costs.
    // Snapshot ownership, unchanged scene/source stamps and exclusive owner-thread access
    // are required. This removes repeated path scans, not a claim of a global CPU speedup.
    for (auto& work : prepared)
        publish(actors[work.index], work, endpoint);
    ++audit_.publications;
    audit_.endpoints += prepared.size();
    audit_.status = PathStatus::success;
    audit_.phase = RestedRetargetPhase::published;
    releaseSources();
}
bool NativeRestedArrivalRetarget::begin(const Document& document,
                                        std::span<ActorState> actors,
                                        float timeStep) {
    if (!recovery_.ready(document, actors))
        return false;
    ++audit_.attempts;
    auto status = recovery_.preflight(document, actors, budget_);
    if (status == PathStatus::success)
        status = capture(document, actors);
    if (status == PathStatus::success)
        status = currentSources(document, actors);
    if (status == PathStatus::success)
        status = previewBraking(document, actors, timeStep);
    if (status != PathStatus::success) {
        refuse(actors, status, refusalStatus(status));
        return false;
    }
    for (const auto& source : sources_)
        if (source.ownsBrake)
            actors[source.index].controller.braking(true);
    audit_.phase = RestedRetargetPhase::braking;
    return true;
}
void NativeRestedArrivalRetarget::advance(const Document& document,
                                          std::span<ActorState> actors,
                                          float timeStep,
                                          bool current) {
    if (audit_.phase == RestedRetargetPhase::idle) {
        if (!begin(document, actors, timeStep))
            return;
    } else if (const auto status = currentSources(document, actors);
               status != PathStatus::success) {
        refuse(actors, status, refusalStatus(status));
        return;
    }
    for (const auto& source : sources_) {
        const auto& actor = actors[source.index];
        if (actor.velocity != Vec3{} || actor.acceleration != Vec3{}) {
            ++audit_.brakingFrames;
            return;
        }
    }
    finish(document, actors, timeStep, current);
}
void NativeRestedArrivalRetarget::update(const Document& document,
                                         std::span<ActorState> actors,
                                         float timeStep,
                                         bool current) try {
    if (audit_.phase == RestedRetargetPhase::published)
        return;
    if (!std::isfinite(timeStep) || timeStep <= 0) {
        refuse(actors, PathStatus::invalidRequest, Proposal::invalidInput);
        return;
    }
    if (!permitted(document.arrivalPlacement)) {
        refuse(actors, PathStatus::invalidRequest, Proposal::denied);
        return;
    }
    if (!current || actors.size() != document.actors.size()) {
        refuse(actors, PathStatus::staleVolume, Proposal::unavailable);
        return;
    }
    if (actors.size() > maximumAgents_) {
        refuse(actors, PathStatus::budgetExceeded, Proposal::budgetExceeded);
        return;
    }
    if (audit_.phase == RestedRetargetPhase::idle && audit_.attempts != 0
        && !recovery_.retriesRefusals())
        return;
    advance(document, actors, timeStep, current);
} catch (const std::bad_alloc&) {
    refuse(actors, PathStatus::budgetExceeded, Proposal::budgetExceeded);
}
} // namespace
std::shared_ptr<IRestedArrivalRetarget>
retireRestedArrivalRetarget(std::shared_ptr<IRestedArrivalRetarget>& owner,
                            RestedRetargetAudit& audit) noexcept {
    // For S retained sources, moving one owner and copying its scalar audit take
    // O(1) time and auxiliary storage. Retained O(S) source payload is unchanged;
    // no controller, physical state or braking flag is updated. The returned token
    // defers all reclamation to the caller's completed commit. Allocator, oracle,
    // plan/controller destruction and native preparation/execution costs are
    // excluded. This is ownership transfer, not a measured CPU optimization.
    auto retired = std::move(owner);
    if (retired) {
        audit = retired->audit();
        if (audit.phase == RestedRetargetPhase::braking)
            audit.phase = RestedRetargetPhase::transferred;
    }
    return retired;
}
std::shared_ptr<IRestedArrivalRetarget>
arrival_detail::makeRestedArrivalRetarget(const ArrivalPlacementPolicy& policy,
                                          const IArrivalPlanPreparation& preparation,
                                          const IArrivalRecoveryPolicy& recovery) {
    if (!policy.valid())
        throw std::invalid_argument("invalid rested arrival policy");
    return recovery.permitted(policy)
               ? std::make_shared<NativeRestedArrivalRetarget>(policy, preparation, recovery)
               : nullptr;
}
std::shared_ptr<IRestedArrivalRetarget>
makeRestedArrivalRetarget(const ArrivalPlacementPolicy& policy) {
    return arrival_detail::makeRestedArrivalRetarget(policy,
                                                     arrival_detail::restedEndpointPreparation(),
                                                     arrival_detail::restedEndpointPolicy());
}
} // namespace rgn_editor
