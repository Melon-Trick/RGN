#pragma once
#include <beyond_the_stars/motion/control/movement_controller.h>
#include <beyond_the_stars/motion/models/navigation_motion_driver.h>

#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>
namespace bts_editor {
// Value snapshot copied on the simulation thread; no live source references.
// Terminal flags are restored after planning, never during route initialization.
struct ActorObservation {
    beyond_the_stars::MovementState movement;
    std::vector<beyond_the_stars::Vec3> targets;
    std::size_t targetIndex{}, completedLegs{}, completedCycles{};
    float waitRemaining{};
    bool arrived{}, parked{};
    std::uint64_t formationSlot{};
    std::optional<beyond_the_stars::NavigationMotionDriverResult> dynamics{};
    std::size_t completedActions{};
};
} // namespace bts_editor
