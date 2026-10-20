#pragma once

#include <memory>

namespace rgn {
class MotionPlan;
class RetainedMemoryBudget;
class TrajectoryConstraint;
namespace motion_detail {
/// Immutable support ownership port for native composition. Matches constraint():
/// unwrap singleton provider plans; return null for absent support or a composite
/// with no single support. Retains the existing constraint owner, never an alias
/// of the plan, its source path, curve, samples or admission. Does not remove any
/// dependencies owned by a host-supplied constraint itself. No callback/allocation
/// or new support certificate; stamp/clearance/read-set checks remain with caller.
/// For D nested singleton owners: O(D) traversal/O(1) local space and one shared
/// reference copy. A leaf is O(1). Compared with aliasing sharedPath(), this avoids
/// pinning O(P+C) source/curve payload across replacement; it is no RSS bound.
/// Allocator/atomic-reference and eventual constraint-destruction costs are separate.
struct MotionPlanSupportAccess {
    [[nodiscard]] static std::shared_ptr<const TrajectoryConstraint>
    retain(const MotionPlan&) noexcept;
    /// Private synchronous support view for an isolated continuous-plan capture.
    /// Shares the source path/curve instead of refitting or copying P route values.
    /// The replacement must certify the SAME geometry/stamp/clearance as the source;
    /// it may observe/refuse execution, never add permissions. One wrapper owner and
    /// one retained source facade are admitted before allocation; control blocks and
    /// allocator overhead remain excluded, as in MotionPlan construction admission.
    /// O(1) added payload/storage, no query callback; source singleton traversal,
    /// allocation, reference contention and eventual reclamation cost separately.
    /// Empty/unsupported plans return empty. No route/action composition is changed.
    [[nodiscard]] static MotionPlan observe(const MotionPlan&,
                                            std::shared_ptr<const TrajectoryConstraint>,
                                            const RetainedMemoryBudget*);
};
} // namespace motion_detail
} // namespace rgn
