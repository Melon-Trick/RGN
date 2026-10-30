#include <rgn/motion/avoidance/physical_avoidance.h>
#include <rgn/motion/control/navigation_driven_step_receipt.h>
#include <rgn/motion/models/navigation_motion_driver.h>

#include <cstddef>
#include <exception>
#include <optional>
#include <stdexcept>
#include <string>

#include <rgn_editor/actors/dynamics.h>
#include <rgn_editor/actors/runtime/motion_publication.h>
#include <rgn_editor/body_audit.h>
#include <rgn_editor/reporting/run_failure_code.h>
#include <rgn_editor/reporting/run_report.h>
#include <rgn_editor/runner.h>
#include <rgn_editor/scene/document.h>
namespace rgn_editor {
bool Runner::proposeDynamics(const Document& document) {
    for (std::size_t i = 0; i < actors_.size(); ++i) {
        auto& actor = actors_[i];
        if (!actor.model || !actor.runnable || actor.parked || actor.reservation || actor.actions)
            continue;
        try {
            const auto target = avoidanceRuntime_->solver().velocity(actor.avoidanceId);
            if (!target)
                throw std::runtime_error("Observation avoidance absente");
            const auto fitted = driveMotionModel(*actor.model,
                                                 document.actors[i].dynamics.driver,
                                                 document.actors[i].dynamics.environment,
                                                 actor.dynamics.motion.state,
                                                 actor.dynamics.control,
                                                 *target,
                                                 timeStep);
            // This port executes the model fitter itself, not a navigation-step
            // classifier. Record its actual producer after success; it supplies
            // no prepared-segment certificate. Never infer from work or velocity.
            actor.proposedDynamics =
                DynamicsFrame{fitted.motion,
                              fitted.control,
                              fitted.modelSteps,
                              rgn::NavigationDrivenStepReceipt{
                                  rgn::NavigationDrivenStepOrigin::model, std::nullopt}};
        } catch (const std::exception& error) {
            fail(i, RunFailureKind::dynamicsStepFailed, error.what(), actor.position);
            report_.agents[i].navigation = RunVerdict::failed;
            halted_ = true;
            return false;
        } catch (...) {
            fail(
                i, RunFailureKind::dynamicsStepFailed, "Echec du modele dynamique", actor.position);
            report_.agents[i].navigation = RunVerdict::failed;
            halted_ = true;
            return false;
        }
    }
    return true;
}
bool Runner::validateDrivenBodies(const Document& document,
                                  const rgn::IPhysicalAvoidance& physical) {
    // Actions follow their validated rail/arc, not ORCA's alternative velocity.
    // Refuse a complete frame before publishing if any live body blocks that motion.
    for (std::size_t i = 0; i < actors_.size(); ++i) {
        auto& actor = actors_[i];
        if (!actor.runnable
            || (!actor.actionPosition && !actor.proposedDynamics && !actor.proposedMotion))
            continue;
        const auto proposal =
            observeActorPose(actor, avoidanceRuntime_->solver(), physical, timeStep);
        if (!proposal)
            return false;
        const auto next = proposal->position;
        auto hit = bodyAudit_->terrain(document.actors[i], actor.position, next);
        auto code = RunFailureKind::terrainCollision;
        for (std::size_t j = 0; !hit && j < actors_.size(); ++j) {
            if (i == j || !document.actors[j].enabled)
                continue;
            const auto& other = actors_[j];
            const auto otherProposal =
                other.runnable
                    ? observeActorPose(other, avoidanceRuntime_->solver(), physical, timeStep)
                    : std::optional{ActorPoseCandidate{other.position, other.velocity}};
            if (!otherProposal)
                return false;
            const auto otherNext = otherProposal->position;
            hit = BodyAudit::actors(document.actors[i],
                                    actor.position,
                                    next,
                                    document.actors[j],
                                    other.position,
                                    otherNext);
            if (hit)
                code = RunFailureKind::actorCollision;
        }
        if (hit) {
            fail(i, code, "Franchissement bloque", hit->position, hit->penetration);
            report_.agents[i].bodyFailed = true;
            report_.agents[i].navigation = RunVerdict::failed;
            halted_ = true;
            return false;
        }
    }
    return true;
}
} // namespace rgn_editor
