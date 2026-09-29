#pragma once
#include <beyond_the_stars/motion/avoidance/avoidance_motion.h>
#include <beyond_the_stars/motion/avoidance/intents/motion_intent_runtime.h>
#include <beyond_the_stars/motion/avoidance/physical_avoidance_intents.h>

#include <memory>
#include <optional>
#include <span>

namespace beyond_the_stars::avoidance_detail {
/// One owner-thread admission transaction. Borrows the runtime, source controllers,
/// settings and cache slots only for run(). Helpers stage candidates; publication
/// always goes through the shared certificate. Replacing a candidate invalidates
/// its previous reactive certificate even if the replacement throws.
class IntentStep final {
public:
    IntentStep(IntentRuntime& backend,
               std::span<const AvoidanceMotionIntent> inputs,
               const AvoidanceIntentSettings& policy,
               std::shared_ptr<MotionIntentCache>& active,
               std::shared_ptr<MotionIntentCache>& prepared)
        : runtime(backend), sources(inputs), settings(policy), cache_(active), prepared_(prepared) {
    }
    [[nodiscard]] AvoidanceIntentResult run(IntentCapture* deferred = nullptr,
                                            bool forWorker = false);
    [[nodiscard]] AvoidanceIntentResult complete(IntentPreparation&);

private:
    [[nodiscard]] AvoidanceIntentResult reuseActive();
    [[nodiscard]] AvoidanceIntentResult reuseRefusal();
    [[nodiscard]] std::optional<bool> needsRecovery();
    [[nodiscard]] AvoidanceIntentResult publishOrdinary(bool preparedCurrent);
    [[nodiscard]] std::shared_ptr<MotionIntentCache> prepareRecovery(bool reusedPreparation);
    [[nodiscard]] AvoidanceIntentResult captureRecovery(IntentCapture&, bool forWorker);
    [[nodiscard]] AvoidanceIntentResult publishRecovery(std::shared_ptr<MotionIntentCache> scratch,
                                                        bool reusedPreparation);
    IntentRuntime& runtime;
    std::span<const AvoidanceMotionIntent> sources;
    const AvoidanceIntentSettings& settings;
    std::shared_ptr<MotionIntentCache>& cache_;
    std::shared_ptr<MotionIntentCache>& prepared_;
    AvoidanceIntentResult result;
    AvoidanceStepResult reactive;
    bool reactivePrepared{};
    const QueryControl* additionalControl{};
    const bool* currentTransaction{};
};
} // namespace beyond_the_stars::avoidance_detail
