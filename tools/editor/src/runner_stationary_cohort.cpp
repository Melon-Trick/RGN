#include <rgn/motion/control/movement_prediction_mode.h>
#include <rgn/motion/control/movement_preparation.h>
#include <rgn/motion/control/stationary_cohort_preparation.h>
#include <rgn/planning/core/query_options.h>

#include <span>

#include <rgn_editor/coordination/arrival/rested_retarget.h>
#include <rgn_editor/coordination/cohorts/cohort_publication.h>
#include <rgn_editor/runner.h>
#include <rgn_editor/scene/document.h>

namespace rgn_editor {
StationaryActorCohortInfo
Runner::prepareStationaryCohort(const Document& document,
                                const rgn::StationaryCohortGrant& grant,
                                std::span<const rgn::MovementPredictionMode> modes,
                                const rgn::QueryControl& execution) {
    if (stationaryCohortPreparing_)
        return {};
    if (reservedActorContinuation_) {
        StationaryActorCohortInfo refused;
        refused.status = rgn::MovementPreparationStatus::unsupportedPlan;
        refused.requestedGrant = grant;
        return refused; // Preserve the receipt of the execution still installed.
    }
    const auto refuse = [&](rgn::MovementPreparationStatus status) {
        stationaryCohort = {};
        stationaryCohort.status = status;
        stationaryCohort.requestedGrant = grant;
        return stationaryCohort;
    };
    if (!current(document) || intentBusy() || trafficBusy() || reservationRecoveryRequested_
        || reservationResumePending_ || restedRetarget.phase == RestedRetargetPhase::braking
        || stationaryGuidance.phase == RestedRetargetPhase::braking
        || grant.forecast.timeStep != timeStep || grant.forecast.startSeconds != seconds)
        return refuse(rgn::MovementPreparationStatus::unsupportedPlan);
    stationaryCohortPreparing_ = true;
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
    } end{stationaryCohortPreparing_};
    auto transaction =
        prepareStationaryActorCohort(document, actors_, seconds, grant, modes, execution);
    if (transaction.info().status != rgn::MovementPreparationStatus::success)
        return stationaryCohort = transaction.info();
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
    halted_ = false;
    report_.stopped = false;
    return stationaryCohort;
}
} // namespace rgn_editor
