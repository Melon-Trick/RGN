#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/framework/memory/shared_budget_allocator.h>
#include <rgn/motion/control/arrival/controller.h>
#include <rgn/motion/control/guidance/owned_stationary_path.h>
#include <rgn/motion/control/guidance/preparation_support.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/movement_prediction_mode.h>
#include <rgn/motion/control/navigation_stationary_ground.h>
#include <rgn/motion/following/navigation_progress_monitor.h>
#include <rgn/motion/trajectory/motion_plan.h>
#include <rgn/motion/trajectory/motion_plan_support.h>
#include <rgn/planning/coordination/arrival/arrival_layout.h>
#include <rgn/planning/coordination/navigation_arrival_layout.h>
#include <rgn/planning/coordination/navigation_rested_arrivals.h>
#include <rgn/planning/core/navigation_path.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/core/query_interruption.h>
#include <rgn/planning/core/query_options.h>
#include <rgn/planning/incremental/navigation_compute_backend.h>
#include <rgn/planning/incremental/navigation_incremental_routes.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <memory>
#include <optional>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

#include <rgn_editor/actors/body.h>
#include <rgn_editor/actors/definition.h>
#include <rgn_editor/actors/runtime/actor_state.h>
#include <rgn_editor/coordination/arrival/placement.h>
#include <rgn_editor/coordination/arrival/rested_retarget.h>
#include <rgn_editor/motion_preview.h>
#include <rgn_editor/scene/document.h>

#include "plan_preparation.h"
#include "recovery_policy.h"

namespace rgn_editor {
namespace {
using namespace rgn;
using guidance_detail::StationaryBodies;
using guidance_detail::StationaryGuidanceSupport;
using namespace arrival_detail;
using foundation_detail::MemoryBudgetExceeded;
using foundation_detail::SharedBudgetAllocator;
bool supportsSourceQuery(const QueryOptions& query) noexcept {
    // The visibility graph minimizes geometric length, without heading states or
    // original terrain cost metadata. Additive zero weights disable those costs;
    // they are mathematical identities, not copied configuration defaults.
    // Refuse requirements this adapter cannot preserve before braking or staging.
    const auto& traversal = query.traversal;
    return query.search.algorithm != SearchAlgorithm::kinematicAStar
           && !query.kinematic.requireGoalDirection && traversal.clearanceWeight == 0
           && traversal.fixedTraversalCost == 0 && traversal.slopeWeight == 0
           && traversal.actionWeight == 0;
}
NavigationStationaryGroundBody body(const ActorDefinition& definition, const ActorState& actor) {
    return {actor.position,
            actor.velocity,
            actor.acceleration,
            actor.avoidanceOffset,
            bodyEnclosingRadius(definition.body,
                                definition.profile.radius,
                                definition.profile.height,
                                definition.profile.radius)};
}
struct HeldPreview {
    RetainedMemoryBudget::Reservation storage;
    std::shared_ptr<const MotionPreview> value;
};
std::shared_ptr<const MotionPreview> preview(const MotionPlan& plan,
                                             const std::shared_ptr<RetainedMemoryBudget>& budget) {
    std::size_t bytes = sizeof(MotionPreview);
    const auto add = [&](std::size_t count, std::size_t size) {
        if (count > (std::numeric_limits<std::size_t>::max() - bytes) / size)
            throw MemoryBudgetExceeded{};
        bytes += count * size;
    };
    bool curved{};
    for (std::size_t i = 0; i < plan.segmentCount(); ++i) {
        const auto segment = plan.segment(i);
        const auto* curve = segment ? segment->trajectory() : nullptr;
        if (!curve)
            continue;
        curved = true;
        add(1, sizeof(std::vector<Vec3>));
        add(std::max<std::size_t>(2, curve->sampleCount()), sizeof(Vec3));
    }
    // Capture curves through the existing native-plan consumer; no second smoother.
    // Reserve header growth conservatively: std::vector's allocation is implementation
    // dependent, so create the guide's single span directly for a discrete plan and
    // require a single retained segment for a curved plan (the construction contract).
    if (curved && plan.segmentCount() != 1)
        throw std::invalid_argument("guidance preview requires one retained segment");
    if (!curved) {
        add(1, sizeof(std::vector<Vec3>));
        add(plan.path().points.size(), sizeof(Vec3));
    }
    auto lease = budget->tryReserve(bytes);
    if (!lease)
        throw MemoryBudgetExceeded{};
    auto held = std::allocate_shared<HeldPreview>(SharedBudgetAllocator<HeldPreview>(budget.get()));
    held->storage = std::move(*lease);
    if (curved) {
        held->value = captureMotionPreview(&plan);
    } else {
        auto view = std::make_shared<MotionPreview>();
        auto& span = view->spans.emplace_back();
        span.reserve(plan.path().points.size());
        for (const auto& point : plan.path().points)
            span.push_back(point.position);
        held->value = std::move(view);
    }
    // O(P) sampling/copying and admitted O(P) payload, P native preview points.
    // The alias shares one lease until UI/timeline releases the last preview; it
    // retains neither source plan nor support. Allocator metadata/small make_shared
    // control block are excluded, as for the legacy preview facade; no RSS bound.
    const auto* value = held->value.get();
    return {std::move(held), value};
}
class StationaryPreparation final : public IArrivalRecoveryPolicy, public IArrivalPlanPreparation {
public:
    bool configurationCurrent(const ArrivalPlacementPolicy& policy) const noexcept override {
        // M authorized identities: O(M) pure comparison/O(1) local storage after the
        // final oracle, no callback/allocation. Exact order/presence is part of the
        // live grant; a callback cannot silently revoke or replace it before swap.
        return policy.guidanceVisibilityPolicy == requestedVisibility_
               && policy.guidanceRouting == requestedRouting_
               && policy.guidancePredictionModes.has_value() == requestedModes_.has_value()
               && (!requestedModes_
                   || std::ranges::equal(*policy.guidancePredictionModes, *requestedModes_));
    }
    Permission permission() const noexcept override {
        return &ArrivalPlacementPolicy::allowStationaryGuidance;
    }
    bool ready(const Document& document, std::span<const ActorState> actors) const override {
        bool requested{}, fixed{};
        for (std::size_t i = 0; i < actors.size(); ++i) {
            const auto& actor = actors[i];
            if (!document.actors[i].enabled)
                continue;
            if (actor.arrived || actor.parked) {
                fixed = true;
                continue;
            }
            if (actor.targets.size() != 1 || !actor.arrivalSubset
                || actor.movementProgress().status != NavigationProgressStatus::stalled)
                return false;
            requested =
                requested
                || !planning_detail::arrivalSubsetFits(*actor.arrivalSubset, {actor.position, 0});
        }
        // Do not spend the single attempt or interrupt members still progressing.
        // This strategy changes spatial access to fixed occupations, not peer scheduling.
        // Arrival is checked against the assigned subregion, not the broader user
        // region: an agent can be inside that region and still lack access to its
        // assigned endpoint. Zero is the radius of the observed point, not a new
        // tolerance. The original subset/goal/tolerances are never rewritten here.
        return fixed && requested;
    }
    bool acceptsBrake(const RecoverySource&, Vec3 position) const noexcept override {
        // The native braking forecast already certifies dynamics and terrain.
        // Guidance is specifically allowed to start outside the original region.
        return position.finite();
    }
    PathStatus preflight(const Document& document,
                         std::span<const ActorState> actors,
                         const std::shared_ptr<RetainedMemoryBudget>& budget) const override {
        const auto compatible = [&](const QueryControl& execution) {
            return !execution.observer
                   && (!execution.memoryBudget || execution.memoryBudget == budget);
        };
        if (!document.arrivalPlacement.valid()
            || !compatible(document.avoidanceIntents.settings.execution))
            return PathStatus::invalidRequest;
        for (std::size_t i = 0; i < actors.size(); ++i) {
            const auto& definition = document.actors[i];
            if (!definition.enabled)
                continue;
            const auto& routing =
                document.arrivalPlacement.stationaryRouting(definition.incremental);
            if (actors[i].targets.size() != 1 || !actors[i].arrivalSubset
                || !supportsSourceQuery(definition.query) || !routing.valid()
                || routing.useFineGraph || (routing.memoryBudget && routing.memoryBudget != budget)
                || !compatible(definition.query.execution))
                return PathStatus::invalidRequest;
            try {
                requireStationaryGroundCompute(document.arrivalPlacement.guidanceVisibilityPolicy,
                                               routing);
            } catch (const NavigationComputeNotSupported&) {
                return PathStatus::invalidRequest;
            }
            if (navigationComputeCapabilities(routing.computeBackend, routing.algorithm).support
                != NavigationComputeSupport::supported)
                return PathStatus::invalidRequest;
        }
        // Freeze the explicit grant BEFORE capture/braking can call terrain code.
        // This O(M) admitted configuration survives all braking frames; no mode
        // list is implicitly supplied and no callback can reseat the caller's grant.
        requestedModes_.reset();
        requestedVisibility_ = document.arrivalPlacement.guidanceVisibilityPolicy;
        if (document.arrivalPlacement.guidancePredictionModes) {
            const auto& modes = *document.arrivalPlacement.guidancePredictionModes;
            requestedModes_.emplace(SharedBudgetAllocator<MovementPredictionMode>(budget.get()));
            requestedModes_->assign(modes.begin(), modes.end());
        }
        return PathStatus::success;
    }
    RecoveryProposal propose(const Document& document,
                             std::span<const ActorState> actors,
                             std::span<const RecoverySource> sources,
                             std::span<NavigationArrivalSubset> output,
                             const std::shared_ptr<RetainedMemoryBudget>& budget) const override {
        if (sources.size() != output.size())
            return {PathStatus::invalidRequest};
        // Every enabled occupation must be in the guarded cohort. Unassigned/foreign
        // bodies need a separate immutable observation contract, not silent omission.
        const auto enabled = static_cast<std::size_t>(std::ranges::count_if(
            document.actors, [](const ActorDefinition& actor) { return actor.enabled; }));
        if (enabled != sources.size())
            return {PathStatus::invalidRequest};
        auto fixed = std::allocate_shared<StationaryBodies>(
            SharedBudgetAllocator<StationaryBodies>(budget.get()),
            SharedBudgetAllocator<NavigationStationaryGroundBody>(budget.get()));
        const auto count = static_cast<std::size_t>(std::ranges::count_if(
            sources, [](const RecoverySource& source) { return !source.restPending; }));
        fixed->reserve(count);
        for (std::size_t i = 0; i < sources.size(); ++i) {
            const auto& source = sources[i];
            if (source.restState.velocity != Vec3{} || source.restState.acceleration != Vec3{})
                return {PathStatus::invalidRequest};
            output[i] = source.subset;
            if (!source.restPending)
                fixed->push_back(body(document.actors[source.index], actors[source.index]));
        }
        maximumChecks_ = document.arrivalPlacement.guidancePairChecks;
        maximumBodies_ = document.arrivalPlacement.maximumAgents;
        requestedRouting_ = document.arrivalPlacement.guidanceRouting;
        bodies_ = std::move(fixed);
        // For B parked bodies and p pending plans: O(n) snapshot traversal and O(B)
        // shared retained observations, replacing potential O(p*B) body copies. Each
        // plan still owns its O(1) oracle, O(F) control signals and native route/curve
        // payload; native visibility construction remains O(V^2*B) plus oracles/search.
        return {PathStatus::success, NavigationRestedArrivalStatus::notRequested, budget->used()};
    }
    bool endpointReplacement() const noexcept override {
        return false;
    }
    bool retriesRefusals() const noexcept override {
        return false;
    }
    void releasePreparation(bool terminal) const noexcept {
        bodies_.reset();
        requestedRouting_.reset();
        if (terminal)
            requestedModes_.reset();
    }
    PathStatus prepare(const ActorState& actor,
                       MovementControllerSettings configured,
                       const ArrivalPlanInput& input,
                       NavigationArrivalSubset subset,
                       PreparedArrivalPlan& work,
                       const std::shared_ptr<RetainedMemoryBudget>& budget,
                       std::size_t& peak) const override try {
        if (!bodies_ || !input.definition || !input.execution)
            return PathStatus::invalidRequest;
        // Own the selected routing/configuration before the first terrain callback.
        auto routing = requestedRouting_.value_or(input.definition->incremental);
        if (routing.memoryBudget && routing.memoryBudget != budget)
            return PathStatus::invalidRequest;
        routing.memoryBudget = budget;
        const auto mover = body(*input.definition, actor);
        work.index = input.index;
        work.subset = subset;
        if (const auto status = admitArrivalIdentifiers(actor.controller.agent(), work, budget);
            status != PathStatus::success)
            return status;
        auto agent = actor.controller.agent();
        const auto* old = actor.controller.motionPlan();
        const auto terrain = old ? motion_detail::MotionPlanSupportAccess::retain(*old) : nullptr;
        if (!terrain || terrain.get() != input.constraint)
            return PathStatus::staleVolume;
        auto support = std::allocate_shared<StationaryGuidanceSupport>(
            SharedBudgetAllocator<StationaryGuidanceSupport>(budget.get()),
            terrain,
            bodies_,
            mover,
            input.clearance,
            maximumChecks_);
        if (const auto status =
                support->configure(input.definition->query.execution, *input.execution, budget);
            status != PathStatus::success)
            return status;
        // Native output admission owns the actual P returned points, O(P), rather
        // than a Studio buffer sized from the graph's worst-case seed count O(B).
        // This also removes a second O(P) coordinate copy. Geometry/search, source
        // adoption by MotionPlan, retained supports and callback costs remain
        // separate; both source generations overlap under the same user ledger.
        auto route = motion_detail::proposeOwnedStationaryGroundPath(
            {mover,
             subset.position,
             *bodies_,
             support->terrain(),
             input.clearance,
             configured.motionPlan.fitting.maximumCurveDeviation,
             maximumBodies_,
             maximumChecks_,
             routing,
             support->execution(),
             requestedVisibility_},
            support->proposalWork());
        peak = std::max(peak, budget->used());
        if (route.result.status != PathStatus::success)
            return route.result.status;
        support->finishProposal();
        auto settings = configured.motionPlan;
        settings.fitting.agentRadius = input.clearance;
        const auto plan =
            MotionPlan::buildConstrained(std::move(route.path), support, 0, settings, budget);
        peak = std::max(peak, budget->used());
        if (support->status() != PathStatus::success)
            return support->status();
        if (plan.status() == MotionPlanStatus::budgetExceeded)
            return PathStatus::budgetExceeded;
        work.controller = motion_detail::makeArrivalRegionController(
            plan, std::move(agent), configured, subset.tolerance);
        if (!work.controller)
            return support->status() == PathStatus::success ? PathStatus::invalidRequest
                                                            : support->status();
        work.preview = preview(plan, budget);
        peak = std::max(peak, budget->used());
        support->beginExecution();
        if (requestedModes_) {
            if (!input.forecasts)
                return PathStatus::invalidRequest;
            const auto status = prepareArrivalMovement(work,
                                                       actor.observedMovement(),
                                                       actor.avoidanceOffset,
                                                       *requestedModes_,
                                                       *input.forecasts,
                                                       support->execution(),
                                                       budget);
            peak = std::max(peak, budget->used());
            if (status != PathStatus::success)
                return status;
        }
        return query_detail::interruptionStatus(support->execution());
    } catch (const NavigationComputeNotSupported&) {
        return PathStatus::invalidRequest;
    }

private:
    mutable std::shared_ptr<const StationaryBodies> bodies_;
    // Owned configuration read-set for this proposal/prepare call chain. Keep the
    // optional request, rather than rewriting provider settings or borrowing Document.
    mutable std::optional<NavigationIncrementalSettings> requestedRouting_;
    mutable StationaryVisibilityPolicy requestedVisibility_{};
    mutable std::optional<foundation_detail::SharedBudgetVector<MovementPredictionMode>>
        requestedModes_;
    mutable std::size_t maximumChecks_{}, maximumBodies_{};
};
class StationaryGuidanceOwner final : public IRestedArrivalRetarget {
public:
    explicit StationaryGuidanceOwner(const ArrivalPlacementPolicy& policy)
        : owner_(arrival_detail::makeRestedArrivalRetarget(policy, preparation_, preparation_)) {}
    void update(const Document& document,
                std::span<ActorState> actors,
                float step,
                bool current) override {
        struct Release {
            Release(const StationaryPreparation& value, const IRestedArrivalRetarget& owner)
                : preparation(value), recovery(owner) {}
            Release(const Release&) = delete;
            Release& operator=(const Release&) = delete;
            Release(Release&&) = delete;
            Release& operator=(Release&&) = delete;
            const StationaryPreparation& preparation;
            const IRestedArrivalRetarget& recovery;
            ~Release() {
                preparation.releasePreparation(recovery.audit().phase
                                               != RestedRetargetPhase::braking);
            }
        } release{preparation_, *owner_};
        owner_->update(document, actors, step, current);
    }
    const RestedRetargetAudit& audit() const noexcept override {
        return owner_->audit();
    }

private:
    StationaryPreparation preparation_;
    std::shared_ptr<IRestedArrivalRetarget> owner_;
};
} // namespace
std::shared_ptr<IRestedArrivalRetarget>
makeStationaryArrivalGuidance(const ArrivalPlacementPolicy& policy) {
    if (!policy.valid())
        throw std::invalid_argument("invalid stationary guidance policy");
    return policy.allowStationaryGuidance ? std::make_shared<StationaryGuidanceOwner>(policy)
                                          : nullptr;
}
StationaryGuidanceDiagnostics
stationaryGuidanceDiagnostics(const MovementController& controller) noexcept {
    const auto* plan = controller.motionPlan();
    const auto* support =
        plan ? dynamic_cast<const StationaryGuidanceSupport*>(plan->constraint()) : nullptr;
    return support ? StationaryGuidanceDiagnostics{true,
                                                   support->status(),
                                                   support->workSnapshot(),
                                                   support->maximumChecks(),
                                                   support->preparationChecks()}
                   : StationaryGuidanceDiagnostics{};
}
} // namespace rgn_editor
