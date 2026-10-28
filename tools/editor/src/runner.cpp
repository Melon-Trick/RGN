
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
    // O(1) source/revision comparison and auxiliary space, without allocation,
    // content hashing or callbacks. Retaining the immutable identity prevents
    // ABA after document destruction. It owns no geometry or movement authority;
    // snapshot payloads, builds and reclamation retain their separate costs.
    return documentSource_ && documentSource_ == document.sourceIdentity()
           && revision_ == document.revision;
}
bool Runner::step(const Document& document) {
    if (cohortPreparing_)
        return false;
    // A foreign argument does not invalidate the actual source or authorize
    // cancellation of its pending work/reservations.
    if (!documentSource_ || documentSource_ != document.sourceIdentity())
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
    if (intentBusy())
        return finishPendingFrame(document, started);
    if (document.formation.enabled && document.formation.moving)
        return stepMovingFormation(document);
    const auto readiness = prepareOrdinaryFrame(document);
    if (readiness != FrameReadiness::ready)
        return readiness == FrameReadiness::pending;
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

// Synchronous completion of an already-owned worker ticket. Readiness alone
// publishes nothing; resume, acceptance and physical frame publication retain
// their original order and owner. No new wait, cancellation or authority exists.
bool Runner::finishPendingFrame(const Document& document, Clock::time_point started) {
    if (!intentStep_->ready())
        return true;
    framePublication_.resume(actors_);
    if (!stepAvoidance(document))
        return false;
    return finishActorFrame(document, started);
}
// Three typed facts for the current frame, not retry/renewal permissions. The
// caller owns all state; ordering is synchronous and exceptions reach step().
// O(1) orchestration/storage excludes all delegated work, allocation and reclaim.
Runner::FrameReadiness Runner::prepareOrdinaryFrame(const Document& document) {
    if (trafficBusy() && !finishReservedTraffic(document))
        return FrameReadiness::pending;
    if (!maintainReservations(document))
        return FrameReadiness::refused;
    if (traffic_ && seconds >= nextTrafficCollection_ && !collectTraffic(document))
        return FrameReadiness::refused;
    if (document.groupTraffic.enabled && reconsiderReservedTraffic(document, asynchronousTraffic_)
        && trafficBusy())
        return FrameReadiness::pending;
    updateArrivalRecovery(document);
    if (asynchronousIntents_)
        framePublication_.capture(actors_);
    if (!prepareActorCommands(document))
        return FrameReadiness::refused;
    return FrameReadiness::ready;
}
// Both existing recovery ports share the same guarded authority. Re-read the
// second phase after the first update, preserving callback/reentrancy ordering.
void Runner::updateArrivalRecovery(const Document& document) {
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
}

} // namespace rgn_editor
