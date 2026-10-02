#include <optional>

#include <rgn_editor/actors/runtime/motion_publication.h>

#include "rgn/motion/avoidance/local_avoidance.h"
#include "rgn/motion/avoidance/physical_avoidance.h"
#include "rgn_editor/actors/definition.h"
#include "rgn_editor/actors/runtime/actor_state.h"

namespace rgn_editor {
using namespace rgn;
ActorSupportResult certifyActorSupport(const ActorState& actor,
                                       const ILocalAvoidance& avoidance,
                                       const IPhysicalAvoidance& physicalAvoidance,
                                       float timeStep) {
    const auto velocity = actor.reservation ? std::optional<Vec3>{actor.preferred}
                                            : avoidance.velocity(actor.avoidanceId);
    if (!velocity)
        return {ActorSupportStatus::missingVelocity, {}};
    // Motion certifies feet + velocity * dt. Integrating at the body's centre
    // and subtracting its offset can round to a different unsupported point.
    const auto physical = physicalAvoidance.motionState(actor.avoidanceId);
    const auto next =
        actor.proposedDynamics
            ? actor.proposedDynamics->motion.state.transform.translation
            : actor.actionPosition.value_or(physical ? physical->position
                                                     : actor.position + *velocity * timeStep);
    const auto* plan = actor.actions ? (actor.actionSupport ? &*actor.actionSupport : nullptr)
                                     : actor.controller.motionPlan();
    const auto* constraint = plan ? plan->constraint() : nullptr;
    if (!actor.actionPosition
        && (!constraint
            || !constraint->permitsSegment(actor.position, next, plan->clearanceRadius()))) {
        return {ActorSupportStatus::outsideSupport, next};
    }
    return {ActorSupportStatus::admitted, next};
}
} // namespace rgn_editor
