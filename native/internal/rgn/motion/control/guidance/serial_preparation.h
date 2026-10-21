#pragma once

#include <rgn/motion/control/guidance/stationary_controller.h>
#include <rgn/motion/control/movement_preparation.h>
#include <rgn/planning/coordination/serial_cohort.h>

#include <cstddef>
#include <span>

namespace rgn::guidance_detail {
/// Immutable, caller-owned read-set, retained until the preparation is destroyed.
/// Requests share the cohort ledger and contain every fixed-body observation.
/// Requests, profiles, modes and controls must be frozen before any callback.
/// initial is exactly rested and matches request.mover in anchor coordinates.
struct StationaryCohortMember {
    StationaryControllerRequest request;
    const NavigationAgentProfile& agent;
    MovementState initial;
    std::span<const MovementPredictionMode> modes;
};
/// Source/read-set and complete continuous space-time certificate port. It must
/// certify fixed bodies, all initial waits and all terminal holds through the
/// common horizon, using the requested tracking margin. Neither method publishes
/// or changes candidates. Only an ordinary noPath permits another order.
class StationaryCohortCertificate {
public:
    StationaryCohortCertificate() = default;
    StationaryCohortCertificate(const StationaryCohortCertificate&) = delete;
    StationaryCohortCertificate& operator=(const StationaryCohortCertificate&) = delete;
    StationaryCohortCertificate(StationaryCohortCertificate&&) = delete;
    StationaryCohortCertificate& operator=(StationaryCohortCertificate&&) = delete;
    virtual ~StationaryCohortCertificate() = default;
    [[nodiscard]] virtual PathStatus sourceStatus() const = 0;
    [[nodiscard]] virtual PathStatus certify(std::span<const PreparedMovementController>,
                                             std::span<const std::size_t>) = 0;
};
/// Conditional spatial producer behind the shared bounded ordering kernel.
/// Earlier members occupy their forecast terminal; later members occupy their
/// frozen initial pose. Each proposed route owns that immutable body snapshot.
/// Forecasts use the ordinary native controller, serial absolute start times and
/// one cumulative physical-step allowance. This is deliberately incomplete:
/// holding every later member at its start excludes some jointly feasible plans.
/// A full certificate is mandatory: spatial hints alone never authorize motion.
/// Pass the explicit tracking margin from the owning reservation configuration.
/// The mover and other cohort bodies are inflated once by that value; fixed
/// observations stay exact. The certificate must use the same margin and body
/// observations. A zero margin is an explicit caller choice, never a fallback.
///
/// Construct and run once under an explicit cohort-search grant. A foreign
/// preparation/certificate exception poisons the producer; it cannot refund work
/// or be run again. Inputs/certificate remain alive and serialized. No live
/// controller/table is mutated. Revalidate before atomic publication and execute
/// complete schedules, including waits; order alone is not execution authority.
class StationarySerialPreparation final : public coordination_detail::SerialCohortPreparation {
public:
    StationarySerialPreparation(std::span<const StationaryCohortMember>,
                                NavigationMotionScheduleSettings,
                                float trackingMargin,
                                StationaryCohortCertificate&,
                                std::shared_ptr<RetainedMemoryBudget>);
    [[nodiscard]] bool reusesPreparationPrefix() const noexcept override;
    [[nodiscard]] PathStatus sourceStatus() const override;
    [[nodiscard]] PathStatus prepare(std::size_t, std::span<const std::size_t>) override;
    void discard(std::size_t) noexcept override;
    [[nodiscard]] PathStatus certify(std::span<const std::size_t>) override;
    [[nodiscard]] std::span<const PreparedMovementController> candidates() const noexcept;
    [[nodiscard]] std::size_t physicalSteps() const noexcept;
    [[nodiscard]] std::size_t preparationChecks(std::size_t) const noexcept;
    [[nodiscard]] std::size_t expandedNodes(std::size_t) const noexcept;

private:
    [[nodiscard]] PathStatus prepareMember(std::size_t, std::span<const std::size_t>);
    [[nodiscard]] std::shared_ptr<const StationaryBodies>
    occupations(std::size_t, std::span<const std::size_t>) const;
    std::span<const StationaryCohortMember> members_;
    NavigationMotionScheduleSettings settings_;
    float trackingMargin_;
    StationaryCohortCertificate& certificate_;
    std::shared_ptr<RetainedMemoryBudget> budget_;
    foundation_detail::SharedBudgetVector<PreparedMovementController> candidates_;
    struct MemberWork {
        std::size_t checks{}, expandedNodes{};
    };
    foundation_detail::SharedBudgetVector<MemberWork> work_;
    std::size_t steps_{};
    bool poisoned_{};
};
} // namespace rgn::guidance_detail
