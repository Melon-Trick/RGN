#include <beyond_the_stars/navigation/ground/ground_navigation_provider.h>

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <limits>
#include <memory>
#include <utility>

#include <bts_editor/actors/serialization/actor_codec.h>
#include <bts_editor/body_audit.h>
#include <bts_editor/reporting/run_report.h>
#include <bts_editor/runner.h>
#include <bts_editor/runner_continuation.h>
#include <bts_editor/timing.h>

#include "bts_editor/navigation/build.h"
#include "bts_editor/scene/document.h"

namespace bts_editor {
using namespace beyond_the_stars;
namespace {
using Clock = std::chrono::steady_clock;
} // namespace
bool Runner::current(const Document& document) const {
    return revision_ == document.revision;
}
bool Runner::rebuildPrepared(const Document& document, const RunnerContinuation* continuation) {
    if (continuation
        && (!document.reservationsEnabled
            || continuation->configuration_ != actorConfiguration(document.actors)
            || continuation->actors_.size() != document.actors.size())) {
        message = "Reprise refusee : configuration des agents modifiee";
        return false;
    }
    const auto start = Clock::now();
    buildMetrics = {};
    if (trafficWork_.valid()) {
        trafficWork_.wait();
        trafficWork_ = {};
    }
    nextGroupTrafficCheck_ = 0;
    routingBudget_.reset();
    if (document.retainedRoutingBudgetBytes) {
        for (const auto& seed : routingSeeds_)
            if (seed && seed->settings.memoryBudget
                && seed->settings.memoryBudget->maximum() == document.retainedRoutingBudgetBytes) {
                routingBudget_ = seed->settings.memoryBudget;
                break;
            }
        if (!routingBudget_)
            routingBudget_ =
                std::make_shared<RetainedMemoryBudget>(document.retainedRoutingBudgetBytes);
    }
    lastGroupTrafficSwitch_ = -std::numeric_limits<double>::infinity();
    actors_.clear();
    navigation_.ground.reset();
    report_ = {};
    timeline_.clear();
    reportRevision_ = document.revision;
    bodyAudit_.reset();
    navigation_.volume.reset();
    navigation_.agentGround.clear();
    navigation_.debug = {};
    navigation_.groundInspection = {};
    navigation_.volumeInspection = {};
    revision_ = std::numeric_limits<std::uint64_t>::max();
    const NavigationBuildInput input{document.triangles,
                                     document.bounds(),
                                     document.actors,
                                     document.ground,
                                     document.inspection,
                                     document.voxelSize};
    auto navigation = nativeNavigationBuilder().build(input, start);
    navigation_ = std::move(navigation.state);
    buildMetrics = navigation.metrics;
    message = std::move(navigation.message);
    if (!navigation.succeeded) {
        report_.error = message;
        buildMs = elapsedMilliseconds(start);
        return false;
    }
    const auto collisionStarted = Clock::now();
    try {
        bodyAudit_ = std::make_shared<BodyAudit>(document.triangles);
    } catch (const std::exception& error) {
        report_.error = error.what();
        message = report_.error;
        buildMs = elapsedMilliseconds(start);
        return false;
    }
    buildMetrics.collisionMs = elapsedMilliseconds(collisionStarted);
    revision_ = document.revision;
    const auto planningStarted = Clock::now();
    const auto result = reset(document, continuation);
    buildMetrics.planningMs = elapsedMilliseconds(planningStarted);
    buildMs = elapsedMilliseconds(start);
    return result;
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
