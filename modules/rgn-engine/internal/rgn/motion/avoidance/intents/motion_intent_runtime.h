#pragma once

#include <rgn/motion/avoidance/physical_avoidance_intents.h>
#include <rgn/motion/constraints/axial_body_projection.h>
#include <rgn/world/geometry/trajectory_constraint.h>

#include <array>
#include <memory>
#include <optional>

namespace rgn::avoidance_detail {
/// One synchronous observation, in anchor coordinates. Radius bounds every orientation
/// of the collision body; support uses the anchor and the supplied clearance radius.
struct IntentObservation {
    std::size_t index{};
    MovementState state;
    Vec3 preferred{}, centerOffset{};
    float radius{}, clearanceRadius{}, effectiveMaximumSpeed{};
    /// Optional tighter immutable body envelope; absent means sphere-only evidence.
    std::optional<motion_detail::AxialBodyProjection> axialProjection;
    std::array<float, 7> profile{};
    std::shared_ptr<const TrajectoryConstraint> support;
    TrajectoryConstraintStamp stamp;
};
/// Borrowed backend port. Preparation never publishes. prepareForecast() recertifies every
/// proposed velocity/support/body pair without publication. commitReactive is the single
/// atomic publication boundary and performs no allocation or host callback.
/// No callback
/// may retain the borrowed buffers or reenter the owning avoidance instance.
class IntentRuntime {
public:
    IntentRuntime() = default;
    IntentRuntime(const IntentRuntime&) = delete;
    IntentRuntime& operator=(const IntentRuntime&) = delete;
    IntentRuntime(IntentRuntime&&) = delete;
    IntentRuntime& operator=(IntentRuntime&&) = delete;
    virtual ~IntentRuntime() = default;
    [[nodiscard]] virtual std::size_t size() const noexcept = 0;
    [[nodiscard]] virtual float timeStep() const noexcept = 0;
    [[nodiscard]] virtual bool observe(std::uint64_t id, IntentObservation& value) const = 0;
    [[nodiscard]] virtual AvoidanceStepResult prepareReactive() = 0;
    [[nodiscard]] virtual Vec3 proposed(std::size_t index) const = 0;
    virtual void commitReactive() noexcept = 0;
    [[nodiscard]] virtual AvoidanceStepResult prepareForecast(std::span<const Vec3> velocities) = 0;
};
/// Owns only immutable intent data and budgeted forecast state. Backend algorithms and
/// publication remain behind IntentRuntime. Calls are serialized by the owning solver.
struct MotionIntentCache;
class IntentPreparation;
struct IntentCapture;
class MotionIntentAdmission final {
public:
    MotionIntentAdmission();
    ~MotionIntentAdmission();
    MotionIntentAdmission(const MotionIntentAdmission&) = delete;
    MotionIntentAdmission& operator=(const MotionIntentAdmission&) = delete;
    MotionIntentAdmission(MotionIntentAdmission&&) = delete;
    MotionIntentAdmission& operator=(MotionIntentAdmission&&) = delete;
    [[nodiscard]] AvoidanceIntentResult step(IntentRuntime& runtime,
                                             std::span<const AvoidanceMotionIntent> sources,
                                             const AvoidanceIntentSettings& settings);
    [[nodiscard]] IntentCapture begin(IntentRuntime&,
                                      std::span<const AvoidanceMotionIntent>,
                                      const AvoidanceIntentSettings&,
                                      bool forWorker);
    [[nodiscard]] AvoidanceIntentResult finish(IntentPreparation&,
                                               IntentRuntime&,
                                               std::span<const AvoidanceMotionIntent>,
                                               const AvoidanceIntentSettings&);
    /// Owner-thread mutations invalidate a suspended step, including restored values.
    /// An admission object accepts only its own latest ticket, without a global ID.
    void invalidatePending() noexcept;

    [[nodiscard]] bool retainPrepared(IntentPreparation&);
    [[nodiscard]] AvoidanceIntentResult adoptPrepared(IntentPreparation&,
                                                      IntentRuntime&,
                                                      std::span<const AvoidanceMotionIntent>,
                                                      const AvoidanceIntentSettings&,
                                                      std::size_t elapsedSteps);

private:
    std::shared_ptr<MotionIntentCache> cache_;
    std::shared_ptr<MotionIntentCache> prepared_;
    std::weak_ptr<IntentPreparation> pending_;
};
} // namespace rgn::avoidance_detail
