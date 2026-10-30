#pragma once

#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/motion/control/navigation_stationary_ground.h>
#include <rgn/planning/core/navigation_path.h>

namespace rgn::motion_detail {
/// Internal admitted output adapter for native plan consumers. The public span
/// proposer and this owner share validation, geometry, search and publication.
/// The caller's immutable query/control contract is unchanged. No movement or
/// fitting authority is conferred. On refusal path/storage are empty.
struct OwnedStationaryGroundPath {
    OwnedStationaryGroundPath() = default;
    OwnedStationaryGroundPath(const OwnedStationaryGroundPath&) = delete;
    OwnedStationaryGroundPath& operator=(const OwnedStationaryGroundPath&) = delete;
    OwnedStationaryGroundPath(OwnedStationaryGroundPath&&) noexcept = default;
    // One source generation per owner. A default memberwise move assignment
    // would release the destination's lease before replacing its old Path.
    // Construction/move construction preserve charge continuously; reuse by
    // assignment is deliberately unavailable, including self-assignment.
    OwnedStationaryGroundPath& operator=(OwnedStationaryGroundPath&&) = delete;
    ~OwnedStationaryGroundPath() = default;
    NavigationStationaryGroundResult result;
    // Release the source payload before its admission; the reservation retains
    // the ledger state even when the preparation facade has already gone away.
    RetainedMemoryBudget::Reservation sourceStorage;
    Path path;
};
/// Charges only the P returned PathPoints, after graph/search storage retires.
/// The lease must survive adoption by MotionPlan, whose constructor admits its
/// own retained generation. Their intentional overlap is not a global RSS bound.
/// Allocation exceptions are translated like the public span proposer; foreign
/// terrain exceptions propagate. Unsupported compute still throws explicitly.
[[nodiscard]] OwnedStationaryGroundPath
proposeOwnedStationaryGroundPath(const NavigationStationaryGroundQuery&,
                                 NavigationStationaryGroundWork&);
} // namespace rgn::motion_detail
