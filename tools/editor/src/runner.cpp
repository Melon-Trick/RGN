
#include <chrono>
#include <exception>
#include <memory>

#include <rgn_editor/coordination/arrival/rested_retarget.h>
#include <rgn_editor/reporting/run_report.h>
#include <rgn_editor/runner.h>
#include <rgn_editor/runner_continuation.h>

#include "rgn_editor/scene/document.h"

namespace rgn_editor {
using namespace rgn;
namespace {
using Clock = std::chrono::steady_clock;
} // namespace
bool Runner::current(const Document& document) const {
    return revision_ == document.revision;
}
bool Runner::step(const Document& document) {
    if (stationaryCohortPreparing_)
        return false;
    if (!current(document)) {
        cancelIntentStep();
        revokeReservedExecution();
        return false;
    }
    report_.stopped = false;
    try {
        if (stepFrame(document))
            return true;
    } catch (const std::exception& error) {
        cancelIntentStep();
        revokeReservedExecution();
        message = error.what();
        halted_ = true;
    }
    report_.stopped = true;
    if (!report_.failed())
        report_.error = "Execution interrompue : " + message;
    return false;
}
bool Runner::stepFrame(const Document& document) {
    if (halted_ || !current(document) || !avoidanceRuntime_
        || actors_.size() != document.actors.size())
        return false;
    const auto started = Clock::now();
    if (reservedActorContinuation_)
        return stepReservedExecution(document, started);
    if (intentBusy()) {
        if (!intentStep_->ready())
            return true;
        framePublication_.resume(actors_);
        if (!stepAvoidance(document))
            return false;
        return finishActorFrame(document, started);
    }
    if (document.formation.enabled && document.formation.moving)
        return stepMovingFormation(document);
    if (trafficBusy() && !finishReservedTraffic(document))
        return true;
    if (!maintainReservations(document))
        return false;
    if (traffic_ && seconds >= nextTrafficCollection_ && !collectTraffic(document))
        return false;
    if (document.groupTraffic.enabled && reconsiderReservedTraffic(document, asynchronousTraffic_)
        && trafficBusy())
        return true;
    // The two explicit recovery owners share one transaction implementation. Serialize
    // their braking phases; neither may replace the other's guarded source mid-flight.
    if (document.arrivalPlacement.allowRestedRetarget
        && stationaryGuidance.phase != RestedRetargetPhase::braking) {
        if (!restedRetarget_)
            restedRetarget_ = makeRestedArrivalRetarget(document.arrivalPlacement);
        restedRetarget_->update(document, actors_, timeStep, current(document));
        restedRetarget = restedRetarget_->audit();
    }
    if (document.arrivalPlacement.allowStationaryGuidance
        && restedRetarget.phase != RestedRetargetPhase::braking) {
        if (!stationaryGuidance_)
            stationaryGuidance_ = makeStationaryArrivalGuidance(document.arrivalPlacement);
        stationaryGuidance_->update(document, actors_, timeStep, current(document));
        stationaryGuidance = stationaryGuidance_->audit();
    }
    if (asynchronousIntents_)
        framePublication_.capture(actors_);
    if (!prepareActorCommands(document))
        return false;
    // In mixed scenes the volume's voxel padding must not clamp grounded bodies.
    // All neighbours share the reciprocal broad phase; retained support is checked per member.
    if (!stepAvoidance(document))
        return false;
    if (intentBusy()) {
        framePublication_.suspend(actors_);
        return true;
    }
    return finishActorFrame(document, started);
}

} // namespace rgn_editor
