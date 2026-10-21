#pragma once
#include <rgn/motion/avoidance/physical_avoidance_intents.h>

#include <memory>
#include <optional>
namespace rgn {
namespace avoidance_detail {
class IntentPreparation;
struct IntentCapture;
} // namespace avoidance_detail
/// Capture phase, not an avoidance algorithm. Initial observation updates a private
/// native controller snapshot exactly once; the host controller remains unchanged.
enum class AvoidanceIntentCaptureStart {
    preparedCommand,
    controllerObservation
};
/// Worker execution requires explicit concurrent-read capabilities on retained oracles.
enum class AvoidanceIntentExecutionThread {
    owner,
    worker
};
class LocalAvoidanceSystem;
/// Owner-thread handle to one isolated, bounded preparation. Execute borrows this
/// handle; the owner must retain it until the worker returns, including cancellation.
/// Never capture its last owning pointer in a worker. No thread/pool is created here.
/// All retained plans, controller settings, observers, ledgers and support owners stay
/// pinned until owner-thread destruction. Neither execute nor a temporary kernel copy
/// may replace those pins. No host callback is copied/invoked under an Engine lock.
///
/// Execute, admission and destruction must not overlap. The owner scheduler must
/// withdraw/join a queued borrow before destruction, even if execute has not started.
/// canRelease checks owner/active execution; it cannot certify an external queue.
/// A blocking host oracle also bounds cancellation latency; no wall-time SLA is implied.
class PreparedAvoidanceIntents final {
public:
    ~PreparedAvoidanceIntents();
    PreparedAvoidanceIntents(const PreparedAvoidanceIntents&) = delete;
    PreparedAvoidanceIntents& operator=(const PreparedAvoidanceIntents&) = delete;
    PreparedAvoidanceIntents(PreparedAvoidanceIntents&&) = delete;
    PreparedAvoidanceIntents& operator=(PreparedAvoidanceIntents&&) = delete;
    [[nodiscard]] bool ready() const noexcept;
    [[nodiscard]] bool canRelease() const noexcept;
    [[nodiscard]] std::optional<AvoidanceIntentResult> diagnostic() const noexcept;
    /// Exactly once, on the owner or an admitted worker; failure is retained in diagnostic().
    void execute();

private:
    friend class LocalAvoidanceSystem;
    explicit PreparedAvoidanceIntents(std::shared_ptr<avoidance_detail::IntentPreparation> work);
    std::shared_ptr<avoidance_detail::IntentPreparation> work_;
};
struct AvoidanceIntentCapture {
    std::unique_ptr<PreparedAvoidanceIntents> work;
    AvoidanceIntentResult result;
};
/// Optional preparation capability. The owner serializes capture/retain/admit with
/// observations and ordinary steps. Capture invokes support only on that owner.
/// Native execution shares the synchronous rollout and publication certificate.
class IPhysicalAvoidancePreparation {
public:
    IPhysicalAvoidancePreparation() = default;
    virtual ~IPhysicalAvoidancePreparation() = default;
    IPhysicalAvoidancePreparation(const IPhysicalAvoidancePreparation&) = default;
    IPhysicalAvoidancePreparation& operator=(const IPhysicalAvoidancePreparation&) = default;
    IPhysicalAvoidancePreparation(IPhysicalAvoidancePreparation&&) = default;
    IPhysicalAvoidancePreparation& operator=(IPhysicalAvoidancePreparation&&) = default;
    [[nodiscard]] virtual AvoidanceIntentCapture
    captureIntents(std::span<const AvoidanceMotionIntent>,
                   const AvoidanceIntentSettings&,
                   AvoidanceIntentCaptureStart,
                   AvoidanceIntentExecutionThread) = 0;
    /// Stores a speculative candidate, publishes no step. Ordinary reactive priority is
    /// preserved; only an exact suffix at the existing recovery trigger can be consumed.
    /// Successful retain ends preparation control: later cancellation of that job does
    /// not revoke the published candidate. Every consuming step checks its own control.
    [[nodiscard]] virtual bool retainPreparedIntents(PreparedAvoidanceIntents&) = 0;
    /// Explicitly certifies/publishes one group step at a common exact elapsed index.
    /// Both preparation and live controls apply through physical publication.
    /// Stale state/frame/plan/profile/support, interruption or failure publishes nothing.
    /// At index zero the source preference must match the captured input (the
    /// privately derived first command for controllerObservation); the certified
    /// output may correct it. Later suffixes require exact next-command alignment.
    [[nodiscard]] virtual AvoidanceIntentResult
    admitPreparedIntents(PreparedAvoidanceIntents&,
                         std::span<const AvoidanceMotionIntent>,
                         const AvoidanceIntentSettings&,
                         std::size_t elapsedSteps) = 0;
};
[[nodiscard]] IPhysicalAvoidancePreparation*
queryPhysicalAvoidancePreparation(ISteeringAgents&) noexcept;

/// Optional suspension of a complete physical step. The ordinary fast path applies
/// immediately and returns no work. A cold forecast returns work without moving any
/// body; execute it with the existing host scheduler, then finish on the owner.
/// One ticket per solver is current. Any successful mutation, ordinary step or new
/// begin invalidates it, even when values are restored. Poll ready() before finish;
/// finish consumes a ready ticket once, including a refused final certificate.
/// Source controllers must not be advanced while pending; replace their revision
/// whenever their intent changes. Owner lifetime/worker rules are those of preparation.
class IPhysicalAvoidanceStep {
public:
    IPhysicalAvoidanceStep() = default;
    virtual ~IPhysicalAvoidanceStep() = default;
    IPhysicalAvoidanceStep(const IPhysicalAvoidanceStep&) = default;
    IPhysicalAvoidanceStep& operator=(const IPhysicalAvoidanceStep&) = default;
    IPhysicalAvoidanceStep(IPhysicalAvoidanceStep&&) = default;
    IPhysicalAvoidanceStep& operator=(IPhysicalAvoidanceStep&&) = default;
    [[nodiscard]] virtual AvoidanceIntentCapture
    beginIntentStep(std::span<const AvoidanceMotionIntent>,
                    const AvoidanceIntentSettings&,
                    AvoidanceIntentExecutionThread) = 0;
    [[nodiscard]] virtual AvoidanceIntentResult
    finishIntentStep(PreparedAvoidanceIntents&,
                     std::span<const AvoidanceMotionIntent>,
                     const AvoidanceIntentSettings&) = 0;
};
[[nodiscard]] IPhysicalAvoidanceStep* queryPhysicalAvoidanceStep(ISteeringAgents&) noexcept;
} // namespace rgn
