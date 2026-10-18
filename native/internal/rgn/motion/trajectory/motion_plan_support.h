#pragma once

#include <memory>

namespace rgn {
class MotionPlan;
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
};
} // namespace motion_detail
} // namespace rgn
