#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/framework/memory/shared_budget_allocator.h>
#include <rgn/motion/control/arrival/controller.h>
#include <rgn/navigation/foundation/navigation_domain.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/coordination/arrival/arrival_layout.h>
#include <rgn/planning/coordination/navigation_arrival_layout.h>
#include <rgn/planning/coordination/navigation_arrival_placement.h>
#include <rgn/planning/core/navigation_path.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/core/query_options.h>
#include <rgn/planning/incremental/navigation_incremental_routes.h>

#include <algorithm>
#include <chrono>
#include <concepts>
#include <cstddef>
#include <memory>
#include <new>
#include <optional>
#include <span>
#include <string>
#include <type_traits>
#include <utility>

#include <rgn_editor/actors/behavior/behavior.h>
#include <rgn_editor/actors/body.h>
#include <rgn_editor/actors/definition.h>
#include <rgn_editor/actors/runtime/actor_state.h>
#include <rgn_editor/coordination/arrival/placement.h>
#include <rgn_editor/motion_preview.h>
#include <rgn_editor/retained_routing.h>
#include <rgn_editor/runner.h>
#include <rgn_editor/scene/document.h>

namespace rgn_editor {
using namespace rgn;
namespace {
struct ArrivalSnapshot {
    const Document& document;
    std::span<const ActorState> actors;
    std::span<const std::size_t> indices;
};
std::optional<NavigationArrivalLayoutParticipant> readArrivalActor(const void* data,
                                                                   std::size_t index) noexcept {
    const auto& snapshot = *static_cast<const ArrivalSnapshot*>(data);
    const auto at = snapshot.indices[index];
    const auto& actor = snapshot.actors[at];
    const auto& definition = snapshot.document.actors[at];
    const auto up = actor.observedMovement().up;
    const auto clearance = bodyClearanceRadius(
        definition.body, definition.profile.radius, definition.profile.height, true);
    return NavigationArrivalLayoutParticipant{
        actor.position,
        actor.targets.front(),
        up * (definition.profile.height * .5F),
        bodyEnclosingRadius(
            definition.body, definition.profile.radius, definition.profile.height, clearance),
        up,
        definition.controller.effectiveArrivalTolerance(),
        definition.controller.waypointTolerance};
}
bool supportsArrivalActor(const ActorState& actor, const ActorDefinition& definition) {
    const auto* plan = actor.controller.motionPlan();
    const auto& policies = definition.query.policies;
    return actor.runnable && !actor.actions && !actor.model && actor.targets.size() == 1
           && definition.behavior.kind == BehaviorKind::once
           && definition.navigationDomain == navigation_domains::ground
           && !definition.traffic.enabled && !policies.generic && !policies.queryFilter
           && !policies.heuristicCalculator && !policies.traversalCostCalculator
           && actor.groundProvider && plan && motion_detail::supportsFixedGroundArrivalPlan(*plan);
}
struct PreparedArrival {
    std::size_t index{};
    NavigationArrivalSubset subset;
    // Compact staging: publication consumes exactly the fields below, whereas ActorState also
    // contains history, reservation/action execution and dynamics that remain in the live actor.
    // For n participants, the reserved record array costs n * sizeof(PreparedArrival), replacing
    // n complete ActorState records without introducing per-record allocations. One transient
    // ActorState serves each query; only its publication payload survives that iteration.
    // Both versions use O(n + P) storage, with P the admitted path payload: this lowers the
    // coefficient of n, not the asymptotic bound. Field transfer performs O(n) move operations
    // without copying path buffers. Both versions' non-query work is O(n + S + R), where S is the
    // total topology span count and R is destruction of replaced/discarded payloads; reclamation is
    // not assumed O(1). Route queries retain their own complexity. The transaction keeps its
    // all-or-nothing publication and conservative path accounting; reducing these records neither
    // raises the quota nor guarantees that every cohort fits it.
    PathResult route;
    MovementController controller;
    std::optional<QueryPathPolicy> effectiveQuery;
    std::shared_ptr<const MotionPreview> preview;
    std::shared_ptr<RetainedActorRouting> retainedRouting;
    NavigationIncrementalInfo retainedInfo;
    double queryMs{};
    std::string status;
};
void publishArrivalActor(ActorState& live, PreparedArrival&& prepared) noexcept {
    static_assert(std::is_nothrow_move_assignable_v<PreparedArrival>,
                  "startup publication requires nonthrowing state moves");
    auto& candidate = prepared;
    live.route = std::move(candidate.route);
    live.controller = std::move(candidate.controller);
    live.effectiveQuery = std::move(candidate.effectiveQuery);
    live.preview = std::move(candidate.preview);
    live.retainedRouting = std::move(candidate.retainedRouting);
    live.retainedInfo = std::move(candidate.retainedInfo);
    live.queryMs += candidate.queryMs;
    ++live.routeRevision;
    live.arrivalSubset = prepared.subset;
    live.status = std::move(candidate.status);
}
struct PlacementFailure {
    PathStatus status;
    const char* reason;
};
/// Query adapters prepare only the supplied private actor. False preserves the live cohort
/// and supplies a diagnostic in the owner's audit/message; neither callback nor inputs escape.
template <class Query>
concept ArrivalRoutePreparation =
    requires(Query query, std::size_t index, NavigationArrivalSubset subset, ActorState& output) {
        { query(index, subset, output) } -> std::same_as<bool>;
    };
/// Owns one startup transaction: immutable observations, admitted staging and publication.
/// The kernel proposes geometry, the injected owner queries routes, and commit is nonthrowing.
class ArrivalPlacementTransaction final {
public:
    ArrivalPlacementTransaction(const Document& document,
                                std::span<const ActorState> actors,
                                ArrivalPlacementAudit& audit)
        : document_(document), actors_(actors), audit_(audit),
          budget_(document.arrivalPlacement.maximumPreparationBytes),
          indices_(foundation_detail::SharedBudgetAllocator<std::size_t>(&budget_)),
          prepared_(foundation_detail::SharedBudgetAllocator<PreparedArrival>(&budget_)),
          subsets_(foundation_detail::SharedBudgetAllocator<NavigationArrivalSubset>(&budget_)) {}
    [[nodiscard]] std::optional<PlacementFailure> captureParticipants() {
        const auto& policy = document_.arrivalPlacement;
        constexpr auto overhead = sizeof(std::size_t) + sizeof(PreparedArrival);
        if (actors_.size() > policy.maximumAgents
            || actors_.size() > policy.maximumPreparationBytes / overhead)
            return PlacementFailure{PathStatus::budgetExceeded,
                                    "Placement : plafond de preparation"};
        paths_ = budget_.tryReserve(0);
        if (!paths_)
            return PlacementFailure{PathStatus::budgetExceeded, "Placement : memoire indisponible"};
        indices_.reserve(actors_.size());
        prepared_.reserve(actors_.size());
        audit_.preparationBytes = std::max(audit_.preparationBytes, budget_.used());
        for (std::size_t index = 0; index < actors_.size(); ++index) {
            if (!document_.actors[index].enabled || actors_[index].targets.empty())
                continue;
            if (!actors_[index].runnable)
                return PlacementFailure{actors_[index].route.status == PathStatus::success
                                            ? PathStatus::noPath
                                            : actors_[index].route.status,
                                        "Placement : trajet initial indisponible"};
            if (!supportsArrivalActor(actors_[index], document_.actors[index]))
                return PlacementFailure{PathStatus::invalidRequest,
                                        "Placement : acteur non pris en charge"};
            indices_.push_back(index);
        }
        audit_.participants = indices_.size();
        return std::nullopt;
    }
    template <ArrivalRoutePreparation Query>
    [[nodiscard]] std::optional<PlacementFailure> prepareRoutes(Query query) {
        if (const auto failure = prepareSubsets())
            return failure;
        for (std::size_t slot = 0; slot < indices_.size(); ++slot) {
            PreparedArrival work;
            work.index = indices_[slot];
            work.subset = subsets_[slot];
            ActorState candidate;
            if (!query(work.index, work.subset, candidate))
                return PlacementFailure{audit_.status, nullptr};
            if (!retainPreparedRoute(candidate))
                return PlacementFailure{PathStatus::budgetExceeded,
                                        "Placement : plafond des trajets prepares"};
            work.subset.position = candidate.controller.motionPlan()->path().points.back().position;
            work.route = std::move(candidate.route);
            work.controller = std::move(candidate.controller);
            work.effectiveQuery = std::move(candidate.effectiveQuery);
            work.preview = std::move(candidate.preview);
            work.retainedRouting = std::move(candidate.retainedRouting);
            work.retainedInfo = std::move(candidate.retainedInfo);
            work.queryMs = candidate.queryMs;
            work.status = std::move(candidate.status);
            prepared_.push_back(std::move(work));
        }
        return std::nullopt;
    }
    [[nodiscard]] std::optional<PlacementFailure> publicationFailure(bool current) const {
        for (const auto index : indices_) {
            const auto& execution = document_.actors[index].query.execution;
            if (execution.cancellationRequested())
                return PlacementFailure{PathStatus::cancelled, "Placement : preparation annulee"};
            if (std::chrono::steady_clock::now() >= execution.deadline)
                return PlacementFailure{PathStatus::timedOut,
                                        "Placement : echeance de preparation"};
        }
        if (!current)
            return PlacementFailure{PathStatus::staleVolume, "Placement : scene modifiee"};
        return std::nullopt;
    }
    void publish(std::span<ActorState> live) noexcept {
        for (auto& work : prepared_)
            publishArrivalActor(live[work.index], std::move(work));
        audit_.applied = !prepared_.empty();
    }

private:
    [[nodiscard]] std::optional<PlacementFailure> prepareSubsets() {
        if (indices_.empty())
            return std::nullopt;
        subsets_.resize(indices_.size());
        const ArrivalSnapshot snapshot{document_, actors_, indices_};
        QueryControl execution;
        for (const auto index : indices_) {
            const auto& source = document_.actors[index].query.execution;
            execution.deadline = std::min(execution.deadline, source.deadline);
            execution.addRuntimeCancellationFlag(source.cancellationFlag);
            for (const auto& flag : source.runtimeCancellationFlags)
                execution.addRuntimeCancellationFlag(flag);
        }
        const auto& policy = document_.arrivalPlacement;
        const auto result =
            prepareNavigationArrivalPlacement(policy.algorithm,
                                              {&snapshot, indices_.size(), &readArrivalActor},
                                              std::span<NavigationArrivalSubset>{subsets_},
                                              policy.option,
                                              policy.maximumOptions,
                                              policy.margin,
                                              budget_,
                                              execution);
        audit_.preparationBytes = std::max(audit_.preparationBytes, result.peakBytes);
        if (result.status != PathStatus::success)
            return PlacementFailure{result.status, "Placement : preparation geometrique refusee"};
        return std::nullopt;
    }
    [[nodiscard]] bool retainPreparedRoute(const ActorState& candidate) {
        const std::size_t components[]{
            pathDynamicStorageBytes(candidate.route.path),
            pathDynamicStorageBytes(candidate.controller.motionPlan()->path()),
            candidate.targets.capacity() * sizeof(Vec3)};
        for (const auto bytes : components) {
            if (bytes > budget_.maximum() - budget_.used()
                || !paths_->resize(paths_->bytes() + bytes))
                return false;
            // A later component can be refused after this one has been admitted. Record
            // that real retained peak before the transaction unwinds; success-only sampling
            // would hide the last partial route's charge. This is telemetry, not a credit
            // change: the same reservations, quota checks and rollback remain authoritative.
            audit_.preparationBytes = std::max(audit_.preparationBytes, budget_.used());
        }
        return true;
    }
    const Document& document_;
    std::span<const ActorState> actors_;
    ArrivalPlacementAudit& audit_;
    RetainedMemoryBudget budget_;
    std::optional<RetainedMemoryBudget::Reservation> paths_;
    foundation_detail::SharedBudgetVector<std::size_t> indices_;
    foundation_detail::SharedBudgetVector<PreparedArrival> prepared_;
    foundation_detail::SharedBudgetVector<NavigationArrivalSubset> subsets_;
};
} // namespace
bool Runner::prepareArrivalActor(const Document& document,
                                 std::size_t index,
                                 NavigationArrivalSubset subset,
                                 ActorState& candidate) {
    const auto& source = actors_[index];
    const auto& definition = document.actors[index];
    candidate.position = source.position;
    candidate.velocity = source.velocity;
    candidate.acceleration = source.acceleration;
    candidate.dynamics = source.dynamics;
    candidate.physicalSupport = source.physicalSupport;
    candidate.groundProvider = source.groundProvider;
    candidate.targets = {subset.position};
    ++arrivalPlacement.preparedRoutes;
    if (!planLeg(candidate, definition, document, false, false)) {
        arrivalPlacement.status = candidate.route.status == PathStatus::success
                                      ? PathStatus::noPath
                                      : candidate.route.status;
        message = "Placement : route physique indisponible";
        return false;
    }
    const auto* plan = candidate.controller.motionPlan();
    const auto radius = definition.controller.effectiveArrivalTolerance();
    if (candidate.actions || candidate.model || !plan
        || !motion_detail::supportsFixedGroundArrivalPlan(*plan)) {
        arrivalPlacement.status = PathStatus::invalidRequest;
        message = "Placement : capacite du trajet non prise en charge";
        return false;
    }
    const NavigationArrivalSubset projected{plan->path().points.back().position, subset.tolerance};
    if (!planning_detail::arrivalSubsetFits({source.targets.front(), radius}, projected)
        || !planning_detail::arrivalSubsetFits(
            {source.controller.motionPlan()->path().points.back().position, radius}, projected)) {
        arrivalPlacement.status = PathStatus::noPath;
        message = "Placement : projection hors de la region demandee";
        return false;
    }
    auto controller = motion_detail::makeArrivalRegionController(
        *plan, candidate.controller.agent(), definition.controller, subset.tolerance);
    if (!controller) {
        arrivalPlacement.status = PathStatus::invalidRequest;
        message = "Placement : precision du sous-plan invalide";
        return false;
    }
    candidate.controller = std::move(*controller);
    return true;
}
bool Runner::prepareArrivalPlacement(const Document& document) try {
    arrivalPlacement = {};
    const auto& policy = document.arrivalPlacement;
    if (!policy.enabled && !policy.allowRestedRetarget && !policy.allowStationaryGuidance)
        return true;
    const auto refuse = [&](PlacementFailure failure) {
        arrivalPlacement.status = failure.status;
        if (failure.reason)
            message = failure.reason;
        return false;
    };
    // Startup placement changes only unexecuted controllers. The group preparation
    // owner subsequently forecasts and admits those exact controllers through the
    // reservation kernel, before any physical step. Runtime replacement needs a
    // separate reservation transaction and therefore remains unsupported here.
    const bool reservedReplacement =
        document.reservationsEnabled
        && (policy.allowRestedRetarget || policy.allowStationaryGuidance);
    if (!policy.valid() || reservedReplacement || document.formation.enabled
        || document.trafficEnabled)
        return refuse(
            {PathStatus::invalidRequest, "Placement reactif : configuration incompatible"});
    ArrivalPlacementTransaction transaction(document, actors_, arrivalPlacement);
    if (const auto failure = transaction.captureParticipants())
        return refuse(*failure);
    if (const auto failure = transaction.prepareRoutes(
            [&](std::size_t index, NavigationArrivalSubset subset, ActorState& output) {
                return prepareArrivalActor(document, index, subset, output);
            }))
        return refuse(*failure);
    if (const auto failure = transaction.publicationFailure(current(document)))
        return refuse(*failure);
    transaction.publish(actors_);
    return true;
} catch (const std::bad_alloc&) {
    arrivalPlacement.status = PathStatus::budgetExceeded;
    message = "Placement : allocation refusee";
    return false;
}
} // namespace rgn_editor
