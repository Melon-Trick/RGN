#include <beyond_the_stars/navigation/ground/ground_navigation_provider.h>

#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>

#include <bts_editor/reporting/run_report.h>
#include <bts_editor/runner.h>
#include <bts_editor/runner_continuation.h>

#include "bts_editor/navigation/build.h"
#include "bts_editor/scene/document.h"

namespace bts_editor {
using namespace beyond_the_stars;
void Runner::resetBuildState(const Document& document) {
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
}
} // namespace bts_editor
