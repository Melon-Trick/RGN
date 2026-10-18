#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/framework/memory/shared_budget_allocator.h>
#include <rgn/motion/control/arrival/controller.h>
#include <rgn/motion/agent/controller_identifier_storage.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/navigation_motion_schedule.h>
#include <rgn/motion/control/schedule/terminal_preview.h>
#include <rgn/motion/trajectory/motion_plan.h>
#include <rgn/motion/trajectory/motion_plan_support.h>
#include <rgn/navigation/foundation/navigation_domain.h>
#include <rgn/planning/coordination/arrival/arrival_layout.h>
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
#include <rgn_editor/motion_preview.h>
#include <rgn_editor/scene/document.h>

namespace rgn_editor {
namespace {
using namespace rgn;
using Proposal = NavigationRestedArrivalStatus;
PathStatus proposalStatus(Proposal value) noexcept {
    switch (value) {
        case Proposal::success:
        case Proposal::notRequested:
            return PathStatus::success;
        case Proposal::budgetExceeded:
            return PathStatus::budgetExceeded;
        case Proposal::cancelled:
            return PathStatus::cancelled;
        case Proposal::timedOut:
            return PathStatus::timedOut;
        case Proposal::unavailable:
            return PathStatus::noPath;
        default:
            return PathStatus::invalidRequest;
    }
}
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
struct Source {
    std::size_t index{};
    std::uint64_t revision{};
    std::shared_ptr<const Path> path;
    TrajectoryConstraintStamp stamp;
    const TrajectoryConstraint* constraint{};
    float clearance{};
    NavigationArrivalSubset subset;
    Vec3 originalGoal;
    float originalTolerance{};
    MovementState restState;
    bool restPending{};
    bool wasBraking{};
    bool ownsBrake{};
};
struct Prepared {
    std::size_t index{};
    NavigationArrivalSubset subset;
    // Declared first so copied identifiers outlive destruction of their controller.
    std::unique_ptr<RetainedMemoryBudget::Reservation> identifiers;
    std::optional<MovementController> controller;
    std::shared_ptr<const MotionPreview> preview;
};
void publish(ActorState& actor, Prepared& work) noexcept {
    static_assert(std::is_nothrow_swappable_v<MovementController>);
    static_assert(std::is_nothrow_swappable_v<decltype(work.identifiers)>);
    using std::swap;
    swap(actor.controller, *work.controller);
    swap(actor.endpointControllerStorage, work.identifiers);
    swap(actor.preview, work.preview);
    actor.arrivalSubset = work.subset;
    ++actor.routeRevision;
    actor.restedRetargeted = true;
    // No position, movement command, parked/arrived flag or requested target changes here.
    // The old query route remains diagnostic source evidence; the native plan is now one point.
}
class NativeRestedArrivalRetarget final : public IRestedArrivalRetarget {
public:
    explicit NativeRestedArrivalRetarget(const ArrivalPlacementPolicy& policy)
        : maximumAgents_(policy.maximumAgents),
          budget_(std::make_shared<RetainedMemoryBudget>(policy.maximumPreparationBytes)),
          sources_(foundation_detail::SharedBudgetAllocator<Source>(budget_.get())) {}
    void update(const Document&, std::span<ActorState>, float timeStep, bool current) override;
    [[nodiscard]] const RestedRetargetAudit& audit() const noexcept override {
        return audit_;
    }

private:
    [[nodiscard]] bool ready(const Document&, std::span<const ActorState>) const;
    [[nodiscard]] bool begin(const Document&, std::span<ActorState>, float timeStep);
    [[nodiscard]] PathStatus capture(const Document&, std::span<const ActorState>);
    [[nodiscard]] PathStatus currentSources(const Document&, std::span<const ActorState>) const;
    [[nodiscard]] PathStatus currentSource(const Document&, const ActorState&, const Source&) const;
    [[nodiscard]] PathStatus executionStatus(const Document&) const noexcept;
    [[nodiscard]] PathStatus
    previewBraking(const Document&, std::span<const ActorState>, float timeStep);
    [[nodiscard]] bool sameRestState(std::span<const ActorState>) const noexcept;
    [[nodiscard]] static std::optional<NavigationRestedArrivalParticipant>
    read(const void*, std::size_t) noexcept;
    [[nodiscard]] PathStatus prepare(const Document&,
                                     std::span<const ActorState>,
                                     std::span<const NavigationArrivalSubset>,
                                     foundation_detail::SharedBudgetVector<Prepared>&);
    [[nodiscard]] PathStatus prepareEndpoint(
        const Document&, const ActorState&, const Source&, NavigationArrivalSubset, Prepared&);
    void advance(const Document&, std::span<ActorState>, float timeStep, bool current);
    void finish(const Document&, std::span<ActorState>, bool current);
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
    struct Snapshot {
        std::span<const Source> sources;
    };
    std::size_t maximumAgents_;
    std::shared_ptr<RetainedMemoryBudget> budget_;
    foundation_detail::SharedBudgetVector<Source> sources_;
    RestedRetargetAudit audit_;
    std::uint64_t sceneRevision_{};
};
bool NativeRestedArrivalRetarget::ready(const Document& document,
                                        std::span<const ActorState> actors) const {
    bool requested{};
    for (std::size_t i = 0; i < actors.size(); ++i) {
        const auto& actor = actors[i];
        if (!document.actors[i].enabled || actor.targets.empty())
            continue;
        if (!actor.arrivalSubset || actor.targets.size() != 1)
            return false;
        const NavigationArrivalSubset region{
            actor.targets.front(), document.actors[i].controller.effectiveArrivalTolerance()};
        const bool fits = pending(actor)
                              ? planning_detail::arrivalSubsetFits(
                                    region, {actor.position, actor.arrivalSubset->tolerance})
                              : planning_detail::arrivalEnvelopeFits(region, {actor.position, 0});
        if (!fits)
            return false;
        requested = requested || pending(actor);
    }
    return requested;
}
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
        if (!planning_detail::arrivalSubsetFits(
                {source.originalGoal, source.originalTolerance},
                {result.terminal.position, source.subset.tolerance}))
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
std::optional<NavigationRestedArrivalParticipant>
NativeRestedArrivalRetarget::read(const void* data, std::size_t index) noexcept {
    const auto& snapshot = *static_cast<const Snapshot*>(data);
    const auto& source = snapshot.sources[index];
    return NavigationRestedArrivalParticipant{source.restState.position,
                                              source.restState.velocity,
                                              source.restState.acceleration,
                                              {source.originalGoal, source.originalTolerance},
                                              source.subset.tolerance,
                                              source.restPending,
                                              true};
}
PathStatus
NativeRestedArrivalRetarget::prepare(const Document& document,
                                     std::span<const ActorState> actors,
                                     std::span<const NavigationArrivalSubset> subsets,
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
        if (const auto status = prepareEndpoint(document, actor, source, subsets[i], work);
            status != PathStatus::success)
            return status;
        prepared.push_back(std::move(work));
    }
    return PathStatus::success;
}
PathStatus NativeRestedArrivalRetarget::prepareEndpoint(const Document& document,
                                                        const ActorState& actor,
                                                        const Source& source,
                                                        NavigationArrivalSubset subset,
                                                        Prepared& work) {
    // currentSource was checked immediately before this call. Capture the immutable
    // support before any terrain callback can mutate the live actor/read-set.
    const auto* plan = actor.controller.motionPlan();
    const auto support = plan ? motion_detail::MotionPlanSupportAccess::retain(*plan) : nullptr;
    if (!support || support.get() != source.constraint)
        return PathStatus::staleVolume;
    const auto* constraint = support.get();
    const auto position = source.restState.position;
    work.index = source.index;
    work.subset = subset;
    const auto bytes = motion_detail::controllerIdentifierStorage(actor.controller.agent());
    if (!bytes || *bytes > budget_->maximum()
        || sizeof(RetainedMemoryBudget::Reservation) > budget_->maximum() - *bytes)
        return PathStatus::budgetExceeded;
    auto identifiers = budget_->tryReserve(*bytes + sizeof(RetainedMemoryBudget::Reservation));
    if (!identifiers)
        return PathStatus::budgetExceeded;
    work.identifiers = std::make_unique<RetainedMemoryBudget::Reservation>(std::move(*identifiers));
    auto agent = actor.controller.agent();
    const auto controllerSettings = document.actors[source.index].controller;
    if (!constraint->permitsSegment(position, position, source.clearance))
        return PathStatus::noPath;
    // Guard the caller-created singleton input before allocation. The native
    // constructor also admits its adopted source, so this small overlap is
    // conservatively charged twice until return; no quota is raised for it.
    auto input = budget_->tryReserve(sizeof(PathPoint));
    if (!input)
        return PathStatus::budgetExceeded;
    Path path;
    path.points.push_back({position});
    auto settings = controllerSettings.motionPlan;
    // Preserve the already certified total clearance; zero is the additive identity,
    // not a new physical radius. Ground support already owns the baked body inset.
    settings.fitting.agentRadius = source.clearance;
    const auto replacement = MotionPlan::buildConstrained(
        std::move(path),
        support,
        0,
        settings,
        budget_);
    observePeak();
    if (replacement.status() == MotionPlanStatus::budgetExceeded)
        return PathStatus::budgetExceeded;
    work.controller = motion_detail::makeArrivalRegionController(
        replacement, std::move(agent), controllerSettings, work.subset.tolerance);
    if (!work.controller)
        return PathStatus::invalidRequest;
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
                                         bool current) {
    for (auto& source : sources_) {
        source.restState = actors[source.index].observedMovement();
        source.restPending = pending(actors[source.index]);
    }
    foundation_detail::SharedBudgetVector<NavigationArrivalSubset> subsets{
        foundation_detail::SharedBudgetAllocator<NavigationArrivalSubset>(budget_.get())};
    subsets.resize(sources_.size());
    const Snapshot snapshot{sources_};
    const auto proposal =
        proposeNavigationRestedArrivals({&snapshot, sources_.size(), &read},
                                        std::span<NavigationArrivalSubset>{subsets},
                                        maximumAgents_,
                                        *budget_,
                                        document.avoidanceIntents.settings.execution);
    audit_.peakPreparationBytes = std::max(audit_.peakPreparationBytes, proposal.peakBytes);
    audit_.proposal = proposal.status;
    if (proposal.status != Proposal::success) {
        refuse(actors, proposalStatus(proposal.status), proposal.status);
        return;
    }
    foundation_detail::SharedBudgetVector<Prepared> prepared{
        foundation_detail::SharedBudgetAllocator<Prepared>(budget_.get())};
    if (const auto status = prepare(document, actors, subsets, prepared);
        status != PathStatus::success) {
        refuse(actors, status, refusalStatus(status));
        return;
    }
    const auto status = currentSources(document, actors);
    if (!document.arrivalPlacement.enabled || !document.arrivalPlacement.allowRestedRetarget) {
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
        publish(actors[work.index], work);
    ++audit_.publications;
    audit_.endpoints += prepared.size();
    audit_.status = PathStatus::success;
    audit_.phase = RestedRetargetPhase::published;
    releaseSources();
}
bool NativeRestedArrivalRetarget::begin(const Document& document,
                                        std::span<ActorState> actors,
                                        float timeStep) {
    if (!ready(document, actors))
        return false;
    ++audit_.attempts;
    auto status = capture(document, actors);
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
    finish(document, actors, current);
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
    if (!document.arrivalPlacement.enabled || !document.arrivalPlacement.allowRestedRetarget) {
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
    advance(document, actors, timeStep, current);
} catch (const std::bad_alloc&) {
    refuse(actors, PathStatus::budgetExceeded, Proposal::budgetExceeded);
}
} // namespace
std::shared_ptr<IRestedArrivalRetarget>
makeRestedArrivalRetarget(const ArrivalPlacementPolicy& policy) {
    if (!policy.valid())
        throw std::invalid_argument("invalid rested arrival policy");
    return policy.allowRestedRetarget ? std::make_shared<NativeRestedArrivalRetarget>(policy)
                                      : nullptr;
}
} // namespace rgn_editor
