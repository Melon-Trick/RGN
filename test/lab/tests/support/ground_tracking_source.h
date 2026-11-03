#pragma once

#include <rgn/motion/control/preparation/driven_step.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/navigation_driven_motion.h>
#include <rgn/motion/control/navigation_driven_step_receipt.h>
#include <rgn/motion/models/navigation_motion_model.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/test_lab/physics/step.h>
#include <rgn/test_lab/scenario.h>

#include <cstddef>
#include <optional>

#include "../../src/physics/context.h"
#include "../../src/physics/driven_prediction.h"
#include "../../src/physics/motion_driver_rollout.h"
#include "../../src/physics/velocity_control_map.h"
#include "../../src/physics/world_attempt.h"
#include "ground_tracking_continuation.h"
#include "ground_tracking_contract.h"

namespace rgn::test_lab::test::ground {
// Source-only composition of the existing captured physics preparer. No World,
// Engine, application method or fake arrival capability. Caller serializes all
// referenced configuration/accounting through the synchronous preparation.
// Origin is written ONLY by the owning native preparer, never inferred from
// work counts. It is a fact of the latest proposal, not publication permission.
// Explicit selection preserves ordinary and deferred terminal consumers.
// O(1) own state/bindings, no allocation; existing preview/fit/replay/support,
// backend/callback/allocation/reclamation costs remain with their owners.
struct GroundCapturedTrackingSource {
    const Scenario& scenario;
    physics_detail::PhysicsBranchWork& work;
    Vec3& previousVelocity;
    NavigationMotionControl& control;
    Vec3 offset;
    std::size_t terminalApproachSteps, neutralPreviewSteps;
    NavigationDrivenSettings settings;
    bool deferArrival;
    std::optional<NavigationDrivenStepOrigin> origin{std::nullopt};

    NavigationDrivenSettings dynamics() const {
        return settings;
    }
    motion_detail::DrivenStepPreparation
    prepareTracking(MovementController& cursor,
                    physics_detail::PhysicsWorldAttempt& attempt,
                    const physics_detail::VelocityControlMap& map,
                    const PhysicsState& source,
                    Vec3,
                    std::size_t,
                    std::size_t) {
        const physics_detail::PhysicsMotionDriverRollout rollout{attempt.preview(), map, offset};
        NavigationDrivenState observed;
        observed.motion.state = rollout.sourceState();
        observed.observedAcceleration = (source.velocity - previousVelocity) / scenario.timeStep;
        observed.control = control;
        const TerminalIntentSelection selection;
        return physics_detail::preparePhysicalDrivenMovement(cursor,
                                                             attempt.preview(),
                                                             {rollout,
                                                              settings,
                                                              observed,
                                                              map,
                                                              offset,
                                                              scenario.timeStep,
                                                              deferArrival ? &selection : nullptr},
                                                             &origin)
            .step;
    }
};
static_assert(GroundTrackingPreparationSource<GroundCapturedTrackingSource>);
static_assert(!GroundContinuationApplication<GroundCapturedTrackingSource>);
} // namespace rgn::test_lab::test::ground
