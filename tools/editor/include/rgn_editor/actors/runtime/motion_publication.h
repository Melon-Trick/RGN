#pragma once
#include <rgn/motion/avoidance/local_avoidance.h>
#include <rgn/motion/avoidance/physical_avoidance.h>

#include <rgn_editor/actors/runtime/actor_state.h>

namespace rgn_editor {
enum class ActorSupportStatus {
    admitted,
    missingVelocity,
    outsideSupport
};
struct ActorSupportResult {
    ActorSupportStatus status;
    Vec3 next{};
};

/// Read-only certification of one runnable actor's candidate anchor. Action
/// positions have their own rail/body certification; this checks ordinary support.
/// The caller must serialize solver access and supply a positive finite timestep.
[[nodiscard]] ActorSupportResult certifyActorSupport(const ActorState& actor,
                                                     const rgn::ILocalAvoidance& avoidance,
                                                     const rgn::IPhysicalAvoidance& physical,
                                                     float timeStep);

/// Publishes an already certified runnable actor, then synchronizes the solver.
/// A synchronization refusal is terminal for the caller's frame: pose fields may
/// already be changed; metadata/trail publication stops there. No rollback promised.
/// Native physical/action results retain priority over fallback Euler integration.
[[nodiscard]] bool publishActorMotion(ActorState& actor,
                                      rgn::ILocalAvoidance& avoidance,
                                      const rgn::IPhysicalAvoidance& physical,
                                      float timeStep);
} // namespace rgn_editor
