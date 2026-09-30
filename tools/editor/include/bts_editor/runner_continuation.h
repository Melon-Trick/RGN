#pragma once

#include <beyond_the_stars/motion/control/movement_controller.h>
#include <beyond_the_stars/motion/models/navigation_motion_driver.h>

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include <bts_editor/actors/runtime/observation.h>
#include <bts_editor/retained_routing.h>

namespace bts_editor {
class Runner;
/// Immutable observations captured on the simulation thread, consumed by a new worker runner.
/// Identity is the complete ordered actor configuration, never the (non-unique) display name.
class RunnerContinuation {
    friend class Runner;
    std::vector<ActorObservation> actors_;
    std::string configuration_;
    double seconds_{};
    RunnerRoutingCache routing_;
};
} // namespace bts_editor
