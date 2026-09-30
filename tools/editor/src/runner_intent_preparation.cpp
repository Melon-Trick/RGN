#include <beyond_the_stars/motion/avoidance/prepared_avoidance_intents.h>

#include <atomic>
#include <memory>

#include <bts_editor/avoidance_intents.h>
#include <bts_editor/runner_intent_preparation.h>

#include "beyond_the_stars/motion/avoidance/physical_avoidance_intents.h"
#include "bts_editor/runner.h"
#include "bts_editor/scene/document.h"
namespace bts_editor {
using namespace beyond_the_stars;
AvoidanceIntentResult
RunnerIntentPreparation::prepare(Runner& runner,
                                 const Document& document,
                                 const std::shared_ptr<const std::atomic_bool>& cancellation) {
    AvoidanceIntentResult result;
    result.status = AvoidanceIntentStatus::unsupportedCapability;
    if (runner.seconds != 0 || !runner.avoidanceRuntime_
        || document.avoidanceIntents.mode != AvoidanceIntentMode::certifiedRecovery
        || !runner.current(document))
        return result;
    if (!runner.observeAvoidanceActors(document) || !runner.collectAvoidanceIntents(document))
        return result;
    auto settings = document.avoidanceIntents.settings;
    if (cancellation)
        settings.execution.addRuntimeCancellationFlag(cancellation);
    if (!settings.execution.memoryBudget)
        settings.execution.memoryBudget = runner.routingBudget_;
    auto* preparation = queryPhysicalAvoidancePreparation(runner.avoidanceRuntime_->solver());
    if (!preparation)
        return result;
    auto capture = preparation->captureIntents(runner.avoidanceIntents_,
                                               settings,
                                               AvoidanceIntentCaptureStart::controllerObservation,
                                               AvoidanceIntentExecutionThread::worker);
    if (!capture.work)
        return capture.result;
    capture.work->execute();
    result = *capture.work->diagnostic();
    if (result.status == AvoidanceIntentStatus::success
        && !preparation->retainPreparedIntents(*capture.work))
        result.status = AvoidanceIntentStatus::stale;
    return result;
}
} // namespace bts_editor
