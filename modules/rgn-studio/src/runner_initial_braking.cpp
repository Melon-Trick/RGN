#include <rgn/motion/control/movement_preparation.h>
#include <rgn/planning/coordination/navigation_reservations.h>
#include <rgn/planning/core/query_options.h>

#include <memory>
#include <span>

#include <rgn_editor/coordination/arrival/rested_retarget.h>
#include <rgn_editor/coordination/cohorts/braking_cohort.h>
#include <rgn_editor/runner.h>
#include <rgn_editor/scene/document.h>

namespace rgn_editor {
BrakingActorCohortInfo Runner::prepareInitialBrakingCohort(const Document& document,
                                                           const rgn::QueryControl& control) {
    if (cohortPreparing_)
        return {};
    if (reservedActorContinuation_) {
        BrakingActorCohortInfo refused;
        refused.requested = true;
        refused.status = rgn::MovementPreparationStatus::unsupportedPlan;
        return refused; // Preserve the receipt and authority already installed.
    }
    const auto braking = [](const auto& owner) {
        return owner && owner->audit().phase == RestedRetargetPhase::braking;
    };
    if (!current(document) || intentBusy() || trafficBusy() || reservationRecoveryRequested_
        || reservationResumePending_ || braking(restedRetarget_) || braking(stationaryGuidance_)
        || (reservations_ && reservations_->info().agents)) {
        initialBraking = {};
        initialBraking.requested = true;
        initialBraking.status = rgn::MovementPreparationStatus::unsupportedPlan;
        return initialBraking;
    }
    cohortPreparing_ = true;
    struct Guard {
        bool& flag;
        explicit Guard(bool& value) : flag(value) {}
        Guard(const Guard&) = delete;
        Guard& operator=(const Guard&) = delete;
        Guard(Guard&&) = delete;
        Guard& operator=(Guard&&) = delete;
        ~Guard() {
            flag = false;
        }
    } guard{cohortPreparing_};
    auto transaction =
        prepareInitialBrakingActorCohort(document, actors_, seconds, timeStep, control);
    initialBraking = transaction.info();
    if (initialBraking.status != rgn::MovementPreparationStatus::success)
        return initialBraking;
    auto published = transaction.publish(document, actors_, seconds);
    initialBraking = transaction.info();
    if (!published)
        return initialBraking;
    // O(1) nonthrowing authority installation, no allocation/callback/physical
    // change. Retired actor payloads remain in transaction until BOTH swaps finish.
    // Native forecasts, table admission and eventual reclamation cost separately.
    reservations_.swap(published.table);
    reservedActorContinuation_.swap(published.execution);
    halted_ = false;
    report_.stopped = false;
    // Other recovery owners/audits stay retained; exclusive reserved execution
    // bypasses their updates. Active braking authority was refused above.
    return initialBraking;
}
} // namespace rgn_editor
