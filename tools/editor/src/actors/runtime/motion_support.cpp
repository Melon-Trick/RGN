#include <rgn_editor/actors/runtime/motion_publication.h>

#include "rgn/motion/avoidance/local_avoidance.h"
#include "rgn/motion/avoidance/physical_avoidance.h"
#include "rgn_editor/actors/runtime/actor_state.h"

namespace rgn_editor {
using namespace rgn;
ActorSupportResult certifyActorSupport(const ActorState& actor,
                                       const ILocalAvoidance& avoidance,
                                       const IPhysicalAvoidance& physicalAvoidance,
                                       float timeStep) {
    // Certify the authoritative next feet anchor. The ordinary fallback uses
    // feet + velocity * dt: integrating at the body's centre and subtracting
    // its offset can round to a different unsupported point.
    const auto pose = observeActorPose(actor, avoidance, physicalAvoidance, timeStep);
    if (!pose)
        return {ActorSupportStatus::missingVelocity, {}};
    const auto next = pose->position;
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
