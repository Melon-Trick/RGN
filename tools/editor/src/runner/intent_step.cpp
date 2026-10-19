#include <rgn/motion/avoidance/physical_avoidance_intents.h>
#include <rgn/motion/avoidance/prepared_avoidance_intents.h>

#include <atomic>
#include <chrono>
#include <future>
#include <memory>
#include <span>
#include <utility>

#include <rgn_editor/runner/intent_step.h>

namespace rgn_editor {
using namespace rgn;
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
bool RunnerIntentStep::waitUntilReady(std::chrono::steady_clock::time_point deadline) const {
    // Completion notification avoids the caller's timer-quantized readiness polling for
    // short native jobs. Per wait: O(1) future operations/auxiliary wrapper storage, no
    // added allocation, captured payload or host callback. For J jobs it takes J owner
    // waits rather than R polling calls; this does not change native forecast complexity.
    // Scheduler, OS blocking/spurious wakeups, worker computation and reclamation have
    // their own costs; this is neither O(1) wall time nor a real-time deadline guarantee.
    // The owner remains serialized and keeps the work alive; only finish publishes it.
    return execution_.valid() && execution_.wait_until(deadline) == std::future_status::ready;
}
AvoidanceIntentResult RunnerIntentStep::finish(IPhysicalAvoidanceStep& solver,
                                               std::span<const AvoidanceMotionIntent> sources) {
    execution_.get();
    return solver.finishIntentStep(*work_, sources, settings_);
}
} // namespace rgn_editor
