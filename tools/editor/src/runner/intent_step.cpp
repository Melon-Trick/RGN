#include <beyond_the_stars/motion/avoidance/physical_avoidance_intents.h>
#include <beyond_the_stars/motion/avoidance/prepared_avoidance_intents.h>

#include <atomic>
#include <chrono>
#include <future>
#include <memory>
#include <span>
#include <utility>

#include <bts_editor/runner/intent_step.h>

namespace bts_editor {
using namespace beyond_the_stars;
RunnerIntentStep::RunnerIntentStep(std::unique_ptr<PreparedAvoidanceIntents> work,
                                   AvoidanceIntentSettings settings,
                                   std::shared_ptr<std::atomic_bool> cancellation)
    : work_(std::move(work)), settings_(std::move(settings)),
      cancellation_(std::move(cancellation)) {}
RunnerIntentStep::~RunnerIntentStep() {
    // Successful finish consumes the future; do not cancel the runner's next frame.
    if (execution_.valid()) {
        cancellation_->store(true, std::memory_order_relaxed);
        execution_.wait();
    }
}
void RunnerIntentStep::start(bool asynchronous) {
    execution_ = std::async(asynchronous ? std::launch::async : std::launch::deferred,
                            [work = work_.get()] { work->execute(); });
    if (!asynchronous)
        execution_.wait();
}
bool RunnerIntentStep::ready() const {
    return execution_.valid()
           && execution_.wait_for(std::chrono::seconds(0)) == std::future_status::ready;
}
AvoidanceIntentResult RunnerIntentStep::finish(IPhysicalAvoidanceStep& solver,
                                               std::span<const AvoidanceMotionIntent> sources) {
    execution_.get();
    return solver.finishIntentStep(*work_, sources, settings_);
}
} // namespace bts_editor
