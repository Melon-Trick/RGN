#include "bts_editor/navigation/build.h"

#include <chrono>
#include <cstddef>
#include <exception>
#include <memory>
#include <utility>

#include <bts_editor/actors/serialization/actor_codec.h>
#include <bts_editor/body_audit.h>
#include <bts_editor/reporting/run_report.h>
#include <bts_editor/runner.h>
#include <bts_editor/runner_continuation.h>
#include <bts_editor/timing.h>

#include "bts_editor/scene/document.h"

namespace bts_editor {
using namespace beyond_the_stars;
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
    revision_ = document.revision;
    const auto planningStarted = Clock::now();
    const auto result = reset(document, continuation);
    buildMetrics.planningMs = elapsedMilliseconds(planningStarted);
    buildMs = elapsedMilliseconds(start);
    return result;
}
} // namespace bts_editor
