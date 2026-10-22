#include <rgn/framework/execution/relative_deadline.h>
#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/motion/control/movement_prediction_mode.h>
#include <rgn/motion/control/movement_preparation.h>
#include <rgn/motion/control/reserved_movement_continuation.h>
#include <rgn/motion/control/stationary_cohort_preparation.h>
#include <rgn/planning/core/query_options.h>

#include <chrono>
#include <memory>
#include <span>

#include <rgn_editor/coordination/arrival/rested_retarget.h>
#include <rgn_editor/coordination/cohorts/cohort_publication.h>
#include <rgn_editor/coordination/reservations/actor_continuation.h>
#include <rgn_editor/runner.h>
#include <rgn_editor/scene/document.h>

namespace rgn_editor {
StationaryActorCohortInfo Runner::prepareConfiguredStationaryCohort(const Document& document) {
    const auto& policy = document.stationaryCohort;
    auto grant = policy.grant;
    grant.forecast.start(seconds);
    const auto refuse = [&] {
        StationaryActorCohortInfo result;
        result.requestedGrant = grant;
        // Inspection/reentrant refusal must not replace a live or in-flight receipt.
        if (!reservedActorContinuation_ && !cohortPreparing_)
            stationaryCohort = result;
        return result;
    };
    if (!policy.ready())
        return refuse();
    rgn::QueryControl control;
    control.memoryBudget =
        std::make_shared<rgn::RetainedMemoryBudget>(policy.execution.maximumWorkspaceBytes);
    if (policy.execution.maximumSeconds > 0) {
        const auto deadline = rgn::execution_detail::relativeDeadline(
            policy.execution.maximumSeconds, std::chrono::steady_clock::now());
        if (!deadline)
            return refuse();
        control.deadline = *deadline;
    }
    return prepareStationaryCohort(document, grant, *policy.modes, control);
}
StationaryActorCohortInfo
Runner::prepareStationaryCohort(const Document& document,
                                const rgn::StationaryCohortGrant& grant,
                                std::span<const rgn::MovementPredictionMode> modes,
                                const rgn::QueryControl& execution) {
    if (cohortPreparing_)
        return {};
    if (reservedActorContinuation_) {
        StationaryActorCohortInfo refused;
        refused.status = rgn::MovementPreparationStatus::unsupportedPlan;
        refused.requestedGrant = grant;
        return refused; // Preserve the receipt of the execution still installed.
    }
    const auto frozen = grant;
    return prepareStationaryCohortImpl(document, frozen, modes, execution);
}
StationaryActorCohortInfo
Runner::prepareRestedStationaryCohort(const Document& document,
                                      const rgn::StationaryCohortGrant& grant,
                                      std::span<const rgn::MovementPredictionMode> modes) {
    const auto frozen = grant;
    StationaryActorCohortInfo refused;
    refused.requestedGrant = frozen;
    refused.status = rgn::MovementPreparationStatus::unsupportedPlan;
    if (cohortPreparing_ || !reservedActorContinuation_)
        return refused;
    auto parent = reservedActorContinuation_;
    const auto view = parent->restedHandoff(actors_, seconds);
    if (view.status != rgn::MovementContinuationStatus::ready) {
        if (view.status == rgn::MovementContinuationStatus::cancelled)
            refused.status = rgn::MovementPreparationStatus::cancelled;
        if (view.status == rgn::MovementContinuationStatus::timedOut)
            refused.status = rgn::MovementPreparationStatus::timedOut;
        return refused;
    }
    return prepareStationaryCohortImpl(document, frozen, modes, *view.control, parent);
}
StationaryActorCohortInfo
Runner::prepareStationaryCohortImpl(const Document& document,
                                    const rgn::StationaryCohortGrant& grant,
                                    std::span<const rgn::MovementPredictionMode> modes,
                                    const rgn::QueryControl& execution,
                                    const std::shared_ptr<IReservedActorContinuation>& parent) {
    const auto refuse = [&](rgn::MovementPreparationStatus status) {
        stationaryCohort = {};
        stationaryCohort.status = status;
        stationaryCohort.requestedGrant = grant;
        return stationaryCohort;
    };
    if (!current(document) || intentBusy() || trafficBusy() || reservationRecoveryRequested_
        || reservationResumePending_ || grant.forecast.timeStep != timeStep
        || grant.forecast.startSeconds != seconds)
        return refuse(rgn::MovementPreparationStatus::unsupportedPlan);
    cohortPreparing_ = true;
    struct EndPreparation {
        bool& busy;
        explicit EndPreparation(bool& value) : busy(value) {}
        EndPreparation(const EndPreparation&) = delete;
        EndPreparation& operator=(const EndPreparation&) = delete;
        EndPreparation(EndPreparation&&) = delete;
        EndPreparation& operator=(EndPreparation&&) = delete;
        ~EndPreparation() {
            busy = false;
        }
    } end{cohortPreparing_};
    auto transaction =
        prepareStationaryActorCohort(document, actors_, seconds, grant, modes, execution, parent);
    stationaryCohort = transaction.info();
    if (stationaryCohort.status != rgn::MovementPreparationStatus::success)
        return stationaryCohort;
    auto published = transaction.publish(document, actors_, seconds);
    stationaryCohort = transaction.info();
    if (!published)
        return stationaryCohort;
    // The actor transaction still owns ALL retired payloads. These O(1),
    // nonthrowing pointer swaps install the table and sole execution authority
    // before any old payload/owner is reclaimed at function exit. No callback,
    // allocation, physical pose or target change occurs in this commit phase.
    // Native preparation/table work, source checks and destruction cost separately.
    reservations_.swap(published.table);
    reservedActorContinuation_.swap(published.execution);
    // The transaction already proved/rechecked exact physical rest. A recovery
    // may still report braking in this frame, before its next update notices rest.
    // Detach it only after successful publication and authority installation;
    // these tokens keep both old owners alive until this commit has finished.
    // Refused requests leave the old owners, flags and diagnostics untouched.
    const auto retiredRetarget = retireRestedArrivalRetarget(restedRetarget_, restedRetarget);
    const auto retiredGuidance =
        retireRestedArrivalRetarget(stationaryGuidance_, stationaryGuidance);
    if (parent)
        initialBraking.transferred = true;
    halted_ = false;
    report_.stopped = false;
    return stationaryCohort;
}
} // namespace rgn_editor
