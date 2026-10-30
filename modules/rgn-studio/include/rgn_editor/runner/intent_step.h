#pragma once
#include <rgn/motion/avoidance/prepared_avoidance_intents.h>

#include <atomic>
#include <chrono>
#include <future>
#include <memory>

namespace rgn_editor {
/// One owner-held native job. The existing host async mechanism borrows its work;
/// the owner cancels and joins before releasing the last native pin. It never
/// moves ownership into the worker and creates no independent scheduler/pool.
class RunnerIntentStep final {
public:
    RunnerIntentStep(std::unique_ptr<rgn::PreparedAvoidanceIntents>,
                     rgn::AvoidanceIntentSettings,
                     std::shared_ptr<std::atomic_bool> cancellation);
    ~RunnerIntentStep();
    RunnerIntentStep(const RunnerIntentStep&) = delete;
    RunnerIntentStep& operator=(const RunnerIntentStep&) = delete;
    RunnerIntentStep(RunnerIntentStep&&) = delete;
    RunnerIntentStep& operator=(RunnerIntentStep&&) = delete;
    void start(bool asynchronous);
    [[nodiscard]] bool ready() const;
    /// Owner-thread wait for completion only; never consumes/publishes a frame or revokes
    /// the retained pins. The caller chooses its deadline and must still call finish().
    /// Returns false for no execution or an expired wait; a ready future wins at any deadline.
    [[nodiscard]] bool waitUntilReady(std::chrono::steady_clock::time_point deadline) const;
    [[nodiscard]] rgn::AvoidanceIntentResult finish(rgn::IPhysicalAvoidanceStep&,
                                                    std::span<const rgn::AvoidanceMotionIntent>);

private:
    std::unique_ptr<rgn::PreparedAvoidanceIntents> work_;
    rgn::AvoidanceIntentSettings settings_;
    std::shared_ptr<std::atomic_bool> cancellation_;
    std::future<void> execution_;
};
} // namespace rgn_editor
