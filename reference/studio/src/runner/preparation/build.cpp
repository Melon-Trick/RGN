#include "rgn_editor/navigation/build.h"

#include <chrono>
#include <exception>
#include <memory>
#include <utility>

#include <rgn_editor/actors/serialization/actor_codec.h>
#include <rgn_editor/body_audit.h>
#include <rgn_editor/reporting/run_report.h>
#include <rgn_editor/runner.h>
#include <rgn_editor/runner_continuation.h>
#include <rgn_editor/timing.h>

#include "rgn_editor/scene/document.h"

namespace rgn_editor {
using namespace rgn;
namespace {
using Clock = std::chrono::steady_clock;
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
    resetBuildState(document);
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
    documentSource_ = document.sourceIdentity();
    revision_ = document.revision;
    const auto planningStarted = Clock::now();
    const auto result = reset(document, continuation);
    buildMetrics.planningMs = elapsedMilliseconds(planningStarted);
    buildMs = elapsedMilliseconds(start);
    return result;
}
} // namespace rgn_editor
