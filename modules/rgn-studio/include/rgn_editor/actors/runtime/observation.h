#pragma once
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/models/navigation_motion_driver.h>

#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>
namespace rgn_editor {
// Value snapshot copied on the simulation thread; no live source references.
// Terminal flags are restored after planning, never during route initialization.
struct ActorObservation {
    rgn::MovementState movement;
    std::vector<rgn::Vec3> targets;
    std::size_t targetIndex{}, completedLegs{}, completedCycles{};
    float waitRemaining{};
    bool arrived{}, parked{};
    std::uint64_t formationSlot{};
    std::optional<rgn::NavigationMotionDriverResult> dynamics{};
    std::size_t completedActions{};
    /// Source read-set only. A newly planned route owns its new revision; restoration never copies
    /// it.
    std::uint64_t sourceRouteRevision{};
};
} // namespace rgn_editor
