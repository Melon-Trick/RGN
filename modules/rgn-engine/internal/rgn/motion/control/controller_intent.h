#pragma once

#include <rgn/motion/control/movement_controller.h>

#include <optional>

namespace rgn::motion_detail {
/// Private geometric/directional candidate for the common physical step kernel.
/// The producer grants terminal response only for an ordered final boundary.
/// These values certify neither derivatives, support, rest nor publication.
/// Value only, no retained resources/authority; cursor mutations belong to the
/// caller's existing ControllerStepTransaction. Failure has an invalid motion.
struct ControllerIntent {
    MovementCommand motion;
    std::optional<Vec3> terminal;
    /// Geometric/user speed ceiling, distinct from the slowed preference.
    float speedLimit{};
};
} // namespace rgn::motion_detail
