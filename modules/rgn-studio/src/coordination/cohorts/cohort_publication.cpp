#include <rgn/framework/memory/owned_budget_memory_resource.h>
#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/framework/memory/shared_budget_allocator.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/movement_prediction_mode.h>
#include <rgn/motion/control/movement_preparation.h>
#include <rgn/motion/control/navigation_stationary_ground.h>
#include <rgn/motion/control/reserved_movement_continuation.h>
#include <rgn/motion/control/schedule/controller_preparation_access.h>
#include <rgn/motion/control/stationary_cohort_preparation.h>
#include <rgn/motion/trajectory/motion_plan_support.h>
#include <rgn/navigation/foundation/navigation_domain.h>
#include <rgn/navigation/ground/ground_navigation_provider.h>
#include <rgn/planning/coordination/navigation_arrival_layout.h>
#include <rgn/planning/core/query_options.h>
#include <rgn/planning/incremental/navigation_compute_backend.h>
#include <rgn/planning/incremental/navigation_incremental_routes.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <memory>
#include <new>
#include <optional>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

#include <rgn_editor/actors/runtime/actor_state.h>
#include <rgn_editor/coordination/cohorts/cohort_publication.h>
#include <rgn_editor/coordination/cohorts/cohort_publication_types.h>
#include <rgn_editor/coordination/reservations/actor_continuation.h>
#include <rgn_editor/scene/document.h>
#include <rgn_editor/scene/reservation_settings.h>

#include "../arrival/plan_preparation.h"
#include "publication_workspace.h"

namespace rgn_editor {
namespace {
using namespace rgn;
using Status = MovementPreparationStatus;
using cohort_detail::interruption;
// One synchronous replacement attempt retains its current authority and borrows the exact
// QueryControl; native capture still owns sources, observations and retained work.
// No callback may renew this grant. Separate public commands retain their own
// explicit grants; no process-wide work or external-physics transaction is implied.
class CohortAttemptContext final {
public:
    CohortAttemptContext(const StationaryCohortGrant& requested,
                         StationaryActorCohortInfo& info,
                         const QueryControl& execution,
                         std::shared_ptr<IReservedActorContinuation> inherited)
        : grant_(requested), info_(info), execution_(execution), inherited_(std::move(inherited)) {
        info_.requestedGrant = grant_;
    }
    ~CohortAttemptContext() = default;
    CohortAttemptContext(const CohortAttemptContext&) = delete;
    CohortAttemptContext& operator=(const CohortAttemptContext&) = delete;
    CohortAttemptContext(CohortAttemptContext&&) = delete;
    CohortAttemptContext& operator=(CohortAttemptContext&&) = delete;
    [[nodiscard]] bool inherit(std::span<const ActorState> actors, double seconds) {
        if (!inherited_)
            return true;
        const auto view = inherited_->restedHandoff(actors, seconds);
        if (view.status != MovementContinuationStatus::ready || view.control != &execution_) {
            info_.status = Status::unsupportedPlan;
            return false;
        }
        info_.inheritedWork = view.spent;
        info_.consumedWork = view.spent;
        if (grant_.forecast.maximumSteps <= view.spent.physicalSteps
            || grant_.maximumOrders <= view.spent.orders
            || grant_.maximumCertificateChecks <= view.spent.certificateChecks) {
            info_.status = Status::budgetExceeded;
            return false;
        }
        grant_.forecast.maximumSteps -= view.spent.physicalSteps;
        grant_.maximumOrders -= view.spent.orders;
        grant_.maximumCertificateChecks -= view.spent.certificateChecks;
        return true;
    }
    [[nodiscard]] const std::shared_ptr<IReservedActorContinuation>& authority() const noexcept {
        return inherited_;
    }
    [[nodiscard]] const StationaryCohortGrant& remainingGrant() const noexcept {
        return grant_;
    }
    // O(1) monotonic accounting in three fixed work units, O(1) retained storage,
    // no local allocation or reclamation. The virtual parent's debit contract is
    // synchronous/noexcept; its implementation and native preparation costs are
    // separate. Refused/discarded candidates spend the same parent's credits.
    // Unknown foreign work consumes the remaining grant, never refunds it.
    [[nodiscard]] bool account() noexcept {
        if (!info_.inheritedWork)
            return true;
        const auto work = info_.unaccountedWork
                              ? CohortPreparationWork{grant_.forecast.maximumSteps,
                                                      grant_.maximumOrders,
                                                      grant_.maximumCertificateChecks}
                              : CohortPreparationWork{info_.preparation.physicalSteps,
                                                      info_.preparation.orders,
                                                      info_.preparation.certificateChecks};
        if (!inherited_->debitHandoff(work)) {
            info_.status = Status::budgetExceeded;
            return false;
        }
        auto& total = *info_.consumedWork;
        total.physicalSteps += work.physicalSteps;
        total.orders += work.orders;
        total.certificateChecks += work.certificateChecks;
        return true;
    }

private:
    StationaryCohortGrant grant_;
    StationaryActorCohortInfo& info_;
    const QueryControl& execution_;
    std::shared_ptr<IReservedActorContinuation> inherited_;
};
} // namespace
struct PreparedStationaryActorCohort::Implementation : cohort_detail::CohortPublicationWorkspace {
    std::pmr::vector<StationaryGroundCohortMember> requests;
    std::pmr::vector<NavigationStationaryGroundBody> fixed;
    PreparedStationaryGroundCohort native;
    std::optional<NavigationIncrementalSettings> routing;
    StationaryVisibilityPolicy visibility;
    std::size_t pairChecks{};
    explicit Implementation(std::shared_ptr<RetainedMemoryBudget> budget)
        : CohortPublicationWorkspace(std::move(budget)), requests(memory.get()),
          fixed(memory.get()) {}

    bool current(const Document& document,
                 std::span<const ActorState> actors,
                 double now) const noexcept {
        return document.arrivalPlacement.guidanceRouting == routing
               && document.arrivalPlacement.guidanceVisibilityPolicy == visibility
               && document.arrivalPlacement.guidancePairChecks == pairChecks
               && CohortPublicationWorkspace::currentSources(document, actors, now);
    }
    // Capture one physical member without callbacks or host mutation. Disabled
    // slots retain their identity; fixed members and movable requests stay distinct.
    Status captureActor(const Document& document,
                        const ActorState& actor,
                        std::size_t i,
                        std::span<const MovementPredictionMode> modes) {
        const auto status = captureSource(document, actor, i, true);
        if (status != Status::success)
            return status;
        auto& source = sources.back();
        if (!source.enabled)
            return Status::success;
        const auto& definition = document.actors[i];
        const auto* plan = actor.controller.motionPlan();
        if (!source.targets || source.arrived) {
            fixed.push_back({source.initial.position, {}, {}, source.offset, source.bodyRadius});
            return Status::success;
        }
        if (source.parked || !plan || !source.terrain || !source.provider
            || !definition.capabilities.walk
            || definition.navigationDomain != navigation_domains::ground
            || !arrival_detail::supportsSourceQuery(definition.query))
            return Status::unsupportedPlan;
        const auto stamp = plan->constraintStamp();
        if (!stamp)
            return Status::unsupportedPlan;
        source.bodyRadius = std::max(source.bodyRadius, actor.controller.agent().radius);
        source.candidate = requests.size();
        const auto precision =
            source.subset ? source.subset->tolerance
                          : motion_detail::ControllerPreparationAccess::settings(actor.controller)
                                .effectiveArrivalTolerance();
        requests.push_back(
            {.identity = i + 1,
             .revision = source.revision + 1,
             .configuration = actor.controller,
             .terrain = source.terrain,
             .expectedSource = *stamp,
             .initial = source.initial,
             .centerOffset = source.offset,
             .target = source.subset ? source.subset->position : source.goal,
             .bodyRadius = source.bodyRadius,
             .clearanceRadius = plan->clearanceRadius(),
             .arrivalPrecision = precision,
             .routing = document.arrivalPlacement.stationaryRouting(definition.incremental),
             .visibility = visibility,
             .maximumPairChecks = pairChecks,
             .modes = modes,
             .execution = definition.query.execution});
        return Status::success;
    }
    Status capture(const Document& document,
                   std::span<const ActorState> actors,
                   double now,
                   const StationaryCohortGrant& grant,
                   std::span<const MovementPredictionMode> modes,
                   const QueryControl& requested) {
        if (actors.empty() || actors.size() != document.actors.size() || !compatible(requested)
            || !compatible(document.avoidanceIntents.settings.execution) || !std::isfinite(now)
            || grant.forecast.startSeconds != now || modes.empty() || document.trafficEnabled
            || document.groupTraffic.enabled
            || (document.formation.enabled && document.formation.moving))
            return Status::unsupportedPlan;
        revision = document.revision;
        seconds = now;
        routing = document.arrivalPlacement.guidanceRouting;
        visibility = document.arrivalPlacement.guidanceVisibilityPolicy;
        pairChecks = document.arrivalPlacement.guidancePairChecks;
        holdSeconds = document.reservationRecovery.goalHoldSeconds;
        tableSettings = reservationSettings(document);
        if (!tableSettings || !std::isfinite(holdSeconds) || holdSeconds < grant.forecast.timeStep)
            return Status::invalidRequest;
        // A host slots, M movers, B fixed bodies and F cancellation slots:
        // O(A+M+B+F) metadata capture with admitted storage of that order. Source
        // paths/support are shared, not cloned. All host values are captured
        // before any world callback; native ordering/search/certification and
        // controller/geometry/allocator/reclamation costs remain separate.
        sources.reserve(actors.size());
        requests.reserve(actors.size());
        fixed.reserve(actors.size());
        for (std::size_t i = 0; i < actors.size(); ++i) {
            const auto status = captureActor(document, actors[i], i, modes);
            if (status != Status::success)
                return status;
        }
        captureControls(document, requested);
        return requests.empty() ? Status::invalidRequest : interruption(control);
    }
};
PreparedStationaryActorCohort
prepareStationaryActorCohort(const Document& document,
                             std::span<const ActorState> actors,
                             double seconds,
                             const StationaryCohortGrant& requested,
                             std::span<const MovementPredictionMode> modes,
                             const QueryControl& execution,
                             std::shared_ptr<IReservedActorContinuation> inherited) {
    PreparedStationaryActorCohort result;
    CohortAttemptContext attempt(requested, result.info_, execution, std::move(inherited));
    if (!attempt.inherit(actors, seconds))
        return result;
    const auto& grant = attempt.remainingGrant();
    const auto account = [&] {
        if (!attempt.account())
            result.implementation_.reset();
    };
    const auto finish = [&]() -> PreparedStationaryActorCohort {
        account();
        return std::move(result);
    };
    if (!execution.memoryBudget || !grant.maximumBodies || !grant.maximumOrders
        || !grant.maximumCertificateChecks)
        return finish();
    try {
        std::shared_ptr<PreparedStationaryActorCohort::Implementation> owner;
        try {
            owner = std::allocate_shared<PreparedStationaryActorCohort::Implementation>(
                foundation_detail::SharedBudgetAllocator<
                    PreparedStationaryActorCohort::Implementation>(execution.memoryBudget.get()),
                execution.memoryBudget);
            owner->inheritedExecution = attempt.authority();
            result.info_.status =
                owner->capture(document, actors, seconds, grant, modes, execution);
            result.info_.deadlineEnabled =
                owner->control.deadline != std::chrono::steady_clock::time_point::max();
        } catch (const std::bad_alloc&) {
            result.info_.status = Status::budgetExceeded;
            return finish();
        } catch (const std::length_error&) {
            result.info_.status = Status::budgetExceeded;
            return finish();
        }
        if (result.info_.status != Status::success)
            return finish();
        // Foreign callbacks are deliberately outside allocation-error translation.
        try {
            owner->native =
                prepareStationaryGroundCohort(owner->requests, owner->fixed, grant, owner->control);
        } catch (const NavigationComputeNotSupported&) {
            result.info_.unaccountedWork = true;
            result.info_.status = Status::unsupportedPlan;
            return finish();
        }
        result.info_.preparation = owner->native.info();
        result.info_.status = owner->native.info().status;
        if (!owner->native)
            return finish();
        // Both publication and execution consume the immutable native receipt.
        // Re-reading caller-owned grant fields after a source callback could weaken
        // the certified padding or select a different clock from the actual forecast.
        const auto preparedGrant = *owner->native.grant();
        try {
            result.info_.status = owner->stage(result.info_,
                                               owner->native,
                                               owner->native.info().endSeconds,
                                               preparedGrant.trackingMargin);
        } catch (const std::bad_alloc&) {
            result.info_.status = Status::budgetExceeded;
            return finish();
        } catch (const std::length_error&) {
            result.info_.status = Status::budgetExceeded;
            return finish();
        }
        if (result.info_.status != Status::success)
            return finish();
        owner->captureExecution(
            result.info_, preparedGrant.forecast.timeStep, preparedGrant.trackingMargin);
        if (!owner->execution) {
            switch (result.info_.execution) {
                case MovementContinuationStatus::budgetExceeded:
                    result.info_.status = Status::budgetExceeded;
                    break;
                case MovementContinuationStatus::cancelled:
                    result.info_.status = Status::cancelled;
                    break;
                case MovementContinuationStatus::timedOut:
                    result.info_.status = Status::timedOut;
                    break;
                case MovementContinuationStatus::stale:
                    result.info_.status = Status::staleSource;
                    break;
                case MovementContinuationStatus::invalidRequest:
                    result.info_.status = Status::invalidRequest;
                    break;
                default:
                    result.info_.status = Status::unsupportedPlan;
                    break;
            }
            return finish();
        }
        result.implementation_ = std::move(owner);
        return finish();
    } catch (...) {
        result.info_.unaccountedWork = true;
        account();
        throw;
    }
}
PublishedActorCohort PreparedStationaryActorCohort::publish(const Document& document,
                                                            std::span<ActorState> actors,
                                                            double seconds) {
    if (!implementation_ || implementation_->busy || implementation_->published)
        return {};
    auto& owner = *implementation_;
    owner.busy = true;
    try {
        info_.status = owner.native.sourceStatus();
        if (info_.status == Status::success)
            info_.status = interruption(owner.control);
        if (info_.status == Status::success && !owner.current(document, actors, seconds))
            info_.status = Status::staleSource;
        if (info_.status != Status::success) {
            owner.busy = false;
            implementation_.reset();
            return {};
        }
        owner.commit(actors, true);
        info_.published = true;
        owner.busy = false;
        return {owner.table, owner.execution};
    } catch (...) {
        owner.busy = false;
        throw;
    }
}
} // namespace rgn_editor
