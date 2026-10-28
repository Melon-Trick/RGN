#pragma once

#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/models/navigation_motion_driver.h>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include <rgn_editor/actors/runtime/observation.h>
#include <rgn_editor/retained_routing.h>

namespace rgn_editor {
class Runner;
struct DocumentSourceIdentity;
/// Immutable observations captured on the simulation thread, consumed by a new worker runner.
/// Identity is the complete ordered actor configuration, never the (non-unique) display name.
class RunnerContinuation {
    friend class Runner;
    std::vector<ActorObservation> actors_;
    std::string configuration_;
    std::shared_ptr<const DocumentSourceIdentity> documentSource_;
    double seconds_{};
    std::uint64_t sourceRevision_{};
    RunnerRoutingCache routing_;
};
} // namespace rgn_editor
