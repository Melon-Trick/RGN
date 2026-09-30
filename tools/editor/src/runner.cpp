
#include <chrono>
#include <cstddef>
#include <exception>
#include <memory>

#include <bts_editor/reporting/run_report.h>
#include <bts_editor/runner.h>
#include <bts_editor/runner_continuation.h>

#include "bts_editor/scene/document.h"

namespace bts_editor {
using namespace beyond_the_stars;
namespace {
using Clock = std::chrono::steady_clock;
} // namespace
bool Runner::current(const Document& document) const {
    return revision_ == document.revision;
}
bool Runner::step(const Document& document) {
    if (!current(document)) {
        cancelIntentStep();
        return false;
    }
    report_.stopped = false;
    try {
        if (stepFrame(document))
            return true;
    } catch (const std::exception& error) {
        cancelIntentStep();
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

} // namespace bts_editor
