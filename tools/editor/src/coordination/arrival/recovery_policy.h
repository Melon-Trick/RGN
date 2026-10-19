#pragma once

#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/planning/coordination/navigation_arrival_layout.h>
#include <rgn/planning/coordination/navigation_rested_arrivals.h>
#include <rgn/planning/core/navigation_path.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/world/geometry/trajectory_constraint.h>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <span>

#include <rgn_editor/coordination/arrival/placement.h>

namespace rgn_editor {
struct ActorState;
struct Document;
namespace arrival_detail {
/// Immutable transaction read-set; the coordinator alone captures and verifies it.
struct RecoverySource {
    std::size_t index{};
    std::uint64_t revision{};
    std::shared_ptr<const rgn::Path> path;
    rgn::TrajectoryConstraintStamp stamp;
    const rgn::TrajectoryConstraint* constraint{};
    float clearance{};
    rgn::NavigationArrivalSubset subset;
    rgn::Vec3 originalGoal;
    float originalTolerance{};
    rgn::MovementState restState;
    bool restPending{}, wasBraking{}, ownsBrake{};
};
struct RecoveryProposal {
    rgn::PathStatus status{rgn::PathStatus::success};
    rgn::NavigationRestedArrivalStatus endpoint{rgn::NavigationRestedArrivalStatus::notRequested};
    std::size_t peakBytes{};
};
/// Recovery selection/target policy, separate from common braking and group publication.
/// Calls are serialized on the owner thread. propose() borrows an exactly rested, guarded
/// complete read-set; it may retain only independently owned immutable configuration,
/// support and observations.
/// It writes private subsets, never actors. Refusals publish nothing. Final source/control
/// checks remain the coordinator's responsibility after all policy/preparation callbacks.
class IArrivalRecoveryPolicy {
public:
    IArrivalRecoveryPolicy() = default;
    IArrivalRecoveryPolicy(const IArrivalRecoveryPolicy&) = delete;
    IArrivalRecoveryPolicy& operator=(const IArrivalRecoveryPolicy&) = delete;
    IArrivalRecoveryPolicy(IArrivalRecoveryPolicy&&) = delete;
    IArrivalRecoveryPolicy& operator=(IArrivalRecoveryPolicy&&) = delete;
    virtual ~IArrivalRecoveryPolicy() = default;
    // Stable field identity, not a captured permission value or callback. The owner
    // can reread the live grant after its final source-oracle pass without dispatch.
    using Permission = bool ArrivalPlacementPolicy::*;
    [[nodiscard]] virtual Permission permission() const noexcept = 0;
    [[nodiscard]] static bool permitted(const ArrivalPlacementPolicy& policy,
                                        Permission selectedGrant) noexcept {
        return selectedGrant && policy.enabled && policy.*selectedGrant;
    }
    [[nodiscard]] bool permitted(const ArrivalPlacementPolicy& policy) const noexcept {
        return permitted(policy, permission());
    }
    [[nodiscard]] virtual bool ready(const Document&, std::span<const ActorState>) const = 0;
    /// Capability/configuration checks before any braking flag or physical state changes.
    [[nodiscard]] virtual rgn::PathStatus
    preflight(const Document&,
              std::span<const ActorState>,
              const std::shared_ptr<rgn::RetainedMemoryBudget>&) const = 0;
    [[nodiscard]] virtual bool acceptsBrake(const RecoverySource&, rgn::Vec3) const noexcept = 0;
    [[nodiscard]] virtual RecoveryProposal
    propose(const Document&,
            std::span<const ActorState>,
            std::span<const RecoverySource>,
            std::span<rgn::NavigationArrivalSubset>,
            const std::shared_ptr<rgn::RetainedMemoryBudget>&) const = 0;
    [[nodiscard]] virtual bool endpointReplacement() const noexcept = 0;
    [[nodiscard]] virtual bool retriesRefusals() const noexcept = 0;
};
[[nodiscard]] const IArrivalRecoveryPolicy& restedEndpointPolicy() noexcept;
} // namespace arrival_detail
} // namespace rgn_editor
