#include <rgn/navigation/ground/ground_navigation_provider.h>

#include <cstdint>
#include <limits>
#include <memory>

#include <rgn_editor/reporting/run_report.h>
#include <rgn_editor/runner.h>
#include <rgn_editor/runner_continuation.h>

#include "rgn_editor/navigation/build.h"
#include "rgn_editor/scene/document.h"

namespace rgn_editor {
using namespace rgn;
void Runner::resetBuildState(const Document& document) {
    if (trafficWork_.valid()) {
        trafficWork_.wait();
        trafficWork_ = {};
    }
    nextGroupTrafficCheck_ = 0;
    actorMotionWork_.reset();
    reservedActorContinuation_.reset();
    reservedExecutionFailure_ = {};
    stationaryCohort = {};
    initialBraking = {};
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
    restedRetarget_.reset();
    restedRetarget = {};
    stationaryGuidance_.reset();
    stationaryGuidance = {};
    navigation_.ground.reset();
    report_ = {};
    timeline_.clear();
    reportRevision_ = document.revision;
    reportSource_ = document.sourceIdentity();
    bodyAudit_.reset();
    navigation_.volume.reset();
    navigation_.agentGround.clear();
    navigation_.debug = {};
    navigation_.groundInspection = {};
    navigation_.volumeInspection = {};
    revision_ = std::numeric_limits<std::uint64_t>::max();
    documentSource_.reset();
}
} // namespace rgn_editor
