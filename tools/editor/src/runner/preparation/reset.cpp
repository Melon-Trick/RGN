#include <rgn/motion/avoidance/local_avoidance.h>

#include <atomic>
#include <limits>
#include <memory>

#include <rgn_editor/actors/serialization/actor_codec.h>
#include <rgn_editor/runner.h>
#include <rgn_editor/runner_continuation.h>

#include "rgn_editor/avoidance/runtime.h"
#include "rgn_editor/scene/document.h"

namespace rgn_editor {
using namespace rgn;
bool Runner::reset(const Document& document) {
    return reset(document, nullptr);
}
bool Runner::reset(const Document& document, const RunnerContinuation* continuation) {
    if (cohortPreparing_)
        return false;
    cancelIntentStep();
    if (!current(document)) {
        return false;
    }
    stationaryCohort = {};
    initialBraking = {};
    framePublication_ = {};
    intentCancellation_->store(false, std::memory_order_relaxed);
    AvoidanceSettings settings;
    settings.timeStep = timeStep;
    avoidanceRuntime_ = createOrcaRuntime(settings);
    actors_.clear();
    seconds = continuation ? continuation->seconds_ : 0;
    actorConfiguration_ = actorConfiguration(document.actors);
    continuationSupported_ = document.reservationsEnabled;
    for (const auto& actor : document.actors) {
        const auto& policy = actor.query.policies;
        if (policy.generic || policy.queryFilter || policy.heuristicCalculator
            || policy.traversalCostCalculator)
            continuationSupported_ = false;
    }
    if (continuation && !continuationSupported_) {
        message = "Reprise refusee : politique externe";
        return false;
    }
    minimumSeparation = std::numeric_limits<float>::infinity();
    blockedSteps = 0;
    arrivalPlacement = {};
    halted_ = false;
    traffic_.reset();
    trafficCollections = 0;
    nextTrafficCollection_ = 0;
    initializeActors(document, continuation);
    if (!initializeTraffic(document))
        return false;
    planActors(document, continuation);
    return admitGroup(document, continuation != nullptr);
}
} // namespace rgn_editor
