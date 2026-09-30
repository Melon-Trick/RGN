#include <exception>
#include <iostream>
#include <optional>

#include <bts_editor/actors/runtime/motion_publication.h>

#include "assertions.h"
#include "beyond_the_stars/motion/avoidance/local_avoidance.h"
#include "beyond_the_stars/motion/control/movement_controller.h"
#include "bts_editor/actors/runtime/actor_state.h"

namespace {
using namespace bts_editor;
using namespace beyond_the_stars;
using editor_tests::require;

void publicationContracts() {
    LocalAvoidanceSystem solver;
    ActorState actor;
    constexpr float dt = .5F;
    require(certifyActorSupport(actor, solver, solver, dt).status
                == ActorSupportStatus::missingVelocity,
            "unknown solver identity cannot certify support");
    const auto id = solver.addAgent({});
    require(id.has_value(), "register actor with the real native solver");
    actor.avoidanceId = *id;
    actor.avoidanceOffset = {0, 0, .9F};
    require(certifyActorSupport(actor, solver, solver, dt).status
                == ActorSupportStatus::outsideSupport,
            "ordinary motion without a certified plan is rejected");

    actor.actionPosition = Vec3{1, 0, 0};
    const auto certified = certifyActorSupport(actor, solver, solver, dt);
    require(certified.status == ActorSupportStatus::admitted && certified.next == Vec3{1, 0, 0}
                && actor.position == Vec3{},
            "action geometry is delegated without publishing a position");
    require(publishActorMotion(actor, solver, solver, dt), "publish authored action anchor");
    require(actor.position == Vec3{1, 0, 0} && actor.velocity == Vec3{2, 0, 0}
                && actor.acceleration == Vec3{4, 0, 0}
                && solver.position(*id) == std::optional<Vec3>{{1, 0, .9F}}
                && actor.trail.back() == actor.position,
            "anchor integration, derivatives and collision center agree");

    actor.actionState = MovementState{{3, 0, 0}, {1, 0, 0}, {2, 0, 0}};
    require(publishActorMotion(actor, solver, solver, dt), "publish acknowledged action state");
    require(actor.position == Vec3{3, 0, 0} && actor.velocity == Vec3{1, 0, 0}
                && actor.acceleration == Vec3{2, 0, 0},
            "full action observation overrides positional proposal and finite difference");

    actor.proposedDynamics.emplace();
    actor.proposedDynamics->motion.state.transform.translation = {5, 0, 0};
    actor.proposedDynamics->motion.state.linearVelocity = {3, 0, 0};
    require(publishActorMotion(actor, solver, solver, dt), "publish certified model state");
    require(actor.position == Vec3{5, 0, 0} && actor.velocity == Vec3{3, 0, 0}
                && !actor.proposedDynamics,
            "model pose has priority and its proposal is consumed");

    actor.landed = true;
    require(publishActorMotion(actor, solver, solver, dt), "publish held kinematic landing");
    require(actor.velocity == Vec3{} && actor.acceleration == Vec3{},
            "host landing policy preserves the held kinematic stop");
    actor.trail.resize(10'000);
    require(publishActorMotion(actor, solver, solver, dt) && actor.trail.size() == 10'000,
            "trail storage remains bounded");

    // A host synchronization refusal retains the existing terminal semantics:
    // body pose changed, but proposal/trail metadata has not been published.
    require(solver.removeAgent(*id), "remove solver identity");
    actor.proposedDynamics.emplace();
    actor.proposedDynamics->motion.state.transform.translation = {7, 0, 0};
    require(!publishActorMotion(actor, solver, solver, dt) && actor.position == Vec3{7, 0, 0}
                && actor.proposedDynamics.has_value(),
            "sync refusal stops metadata publication and requires caller reset");
}
} // namespace

int main() {
    try {
        publicationContracts();
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
    return 0;
}
