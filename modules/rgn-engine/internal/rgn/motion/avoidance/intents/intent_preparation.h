#pragma once
#include <rgn/motion/avoidance/intents/motion_intent_cache.h>
#include <rgn/world/geometry/trajectory_constraint_execution.h>

#include <atomic>
#include <thread>
namespace rgn {
class LocalAvoidanceSystem;
}
namespace rgn::avoidance_detail {
enum class IntentCaptureStart {
    preparedCommand,
    controllerObservation
};
/// Owner-thread retained work; execute borrows it and must not acquire last ownership.
/// The owner must join/poll completion before destruction, including cancellation.
/// Exclusive owning work. Capture/admission belong to the owner thread. execute may
/// run on a worker only after every retained oracle explicitly opts in. Scheduling,
/// queue admission and polling belong to the existing host scheduler. No live runtime
/// or controller is retained, and no worker operation can publish.
struct IntentCapture;
class IntentPreparation final {
public:
    explicit IntentPreparation(std::shared_ptr<MotionIntentCache> value)
        : cache_(std::move(value)), sources_(&cache_->resource),
          reactiveCommands_(&cache_->resource), owner_(std::this_thread::get_id()) {}
    ~IntentPreparation() = default;
    IntentPreparation(IntentPreparation&&) = delete;
    IntentPreparation& operator=(IntentPreparation&&) = delete;
    IntentPreparation(const IntentPreparation&) = delete;
    IntentPreparation& operator=(const IntentPreparation&) = delete;
    [[nodiscard]] bool releasable() const noexcept {
        return owner_ == std::this_thread::get_id()
               && (!started_.load(std::memory_order_acquire) || ready());
    }
    [[nodiscard]] bool ready() const noexcept {
        return completed_.load(std::memory_order_acquire);
    }
    [[nodiscard]] std::optional<AvoidanceIntentResult> diagnostic() const noexcept {
        return ready() ? std::optional<AvoidanceIntentResult>{result_} : std::nullopt;
    }

private:
    friend class MotionIntentAdmission;
    friend class IntentStep;
    friend IntentCapture captureIntentPreparation(IntentRuntime&,
                                                  std::span<const AvoidanceMotionIntent>,
                                                  const AvoidanceIntentSettings&,
                                                  bool,
                                                  IntentCaptureStart);
    friend void executeIntentPreparation(IntentPreparation&);
    void account(const AvoidanceIntentSettings&);
    /// Owner-only capture stage after accounting. Copies the full retained graph,
    /// rechecks its worker capability and validates the live read-set after all
    /// callbacks. Failure leaves only private partial storage, never host motion.
    [[nodiscard]] bool captureSources(IntentRuntime&,
                                      std::span<const AvoidanceMotionIntent>,
                                      const AvoidanceIntentSettings&,
                                      bool forWorker,
                                      AvoidanceIntentResult&);
    /// Advances only the private controller copies to derive their first commands,
    /// then revalidates the live physical read-set without comparing preferences.
    /// The host controllers/states and the captured settings remain unmodified.
    [[nodiscard]] bool captureControllerCommands(IntentRuntime&,
                                                 const AvoidanceIntentSettings&,
                                                 AvoidanceIntentResult&);
    std::shared_ptr<MotionIntentCache> cache_;
    std::pmr::vector<AvoidanceMotionIntent> sources_;
    std::pmr::vector<Vec3> reactiveCommands_;
    RetainedMemoryBudget::Reservation localCapture_, sharedCapture_;
    AvoidanceIntentSettings settings_;
    AvoidanceIntentResult result_;
    AvoidanceStepResult reactive_;
    std::thread::id owner_;
    bool workerAllowed_{}, adopted_{};
    bool requiredStep_{}, current_{true}; // owner-only; the worker never reads these fields
    std::atomic_bool started_, completed_;
};
struct IntentCapture {
    std::shared_ptr<IntentPreparation> work;
    AvoidanceIntentResult result;
};
[[nodiscard]] IntentCapture
captureIntentPreparation(IntentRuntime&,
                         std::span<const AvoidanceMotionIntent>,
                         const AvoidanceIntentSettings&,
                         bool forWorker,
                         IntentCaptureStart start = IntentCaptureStart::preparedCommand);
/// Exclusive access, exactly once; caller/future owns the work until execution returns.
void executeIntentPreparation(IntentPreparation&);
[[nodiscard]] bool
captureIntentController(IntentForecast&, MotionIntentCache&, const MovementController&);

} // namespace rgn::avoidance_detail
