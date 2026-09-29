#pragma once
#include <beyond_the_stars/motion/avoidance/prepared_avoidance_intents.h>

#include <atomic>
#include <future>
#include <memory>

namespace bts_editor {
/// One owner-held native job. The existing host async mechanism borrows its work;
/// the owner cancels and joins before releasing the last native pin. It never
/// moves ownership into the worker and creates no independent scheduler/pool.
class RunnerIntentStep final {
public:
    RunnerIntentStep(std::unique_ptr<beyond_the_stars::PreparedAvoidanceIntents>,
                     beyond_the_stars::AvoidanceIntentSettings,
                     std::shared_ptr<std::atomic_bool> cancellation);
    ~RunnerIntentStep();
    RunnerIntentStep(const RunnerIntentStep&) = delete;
    RunnerIntentStep& operator=(const RunnerIntentStep&) = delete;
    RunnerIntentStep(RunnerIntentStep&&) = delete;
    RunnerIntentStep& operator=(RunnerIntentStep&&) = delete;
    void start(bool asynchronous);
    [[nodiscard]] bool ready() const;
    [[nodiscard]] beyond_the_stars::AvoidanceIntentResult
    finish(beyond_the_stars::IPhysicalAvoidanceStep&,
           std::span<const beyond_the_stars::AvoidanceMotionIntent>);

private:
    std::unique_ptr<beyond_the_stars::PreparedAvoidanceIntents> work_;
    beyond_the_stars::AvoidanceIntentSettings settings_;
    std::shared_ptr<std::atomic_bool> cancellation_;
    std::future<void> execution_;
};
} // namespace bts_editor
