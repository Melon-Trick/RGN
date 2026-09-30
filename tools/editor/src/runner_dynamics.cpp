#include <beyond_the_stars/motion/models/navigation_motion_driver.h>

#include <cstddef>
#include <exception>
#include <stdexcept>
#include <string>

#include <bts_editor/actors/dynamics.h>
#include <bts_editor/body_audit.h>
#include <bts_editor/reporting/run_report.h>
#include <bts_editor/runner.h>
#include <bts_editor/scene/document.h>
namespace bts_editor {
bool Runner::proposeDynamics(const Document& document) {
    for (std::size_t i = 0; i < actors_.size(); ++i) {
        auto& actor = actors_[i];
        if (!actor.model || !actor.runnable || actor.parked || actor.reservation || actor.actions)
            continue;
        try {
            const auto target = avoidanceRuntime_->solver().velocity(actor.avoidanceId);
            if (!target)
                throw std::runtime_error("Observation avoidance absente");
            actor.proposedDynamics = driveMotionModel(*actor.model,
                                                      document.actors[i].dynamics.driver,
                                                      document.actors[i].dynamics.environment,
                                                      actor.dynamics.motion.state,
                                                      actor.dynamics.control,
                                                      *target,
                                                      timeStep);
        } catch (const std::exception& error) {
            fail(i, "dynamics_step_failed", error.what(), actor.position);
            report_.agents[i].navigation = RunVerdict::failed;
            halted_ = true;
            return false;
        } catch (...) {
            fail(i, "dynamics_step_failed", "Echec du modele dynamique", actor.position);
            report_.agents[i].navigation = RunVerdict::failed;
            halted_ = true;
            return false;
        }
    }
    return true;
}
bool Runner::validateDrivenBodies(const Document& document) {
    // Actions follow their validated rail/arc, not ORCA's alternative velocity.
    // Refuse a complete frame before publishing if any live body blocks that motion.
    for (std::size_t i = 0; i < actors_.size(); ++i) {
        auto& actor = actors_[i];
        if (!actor.actionPosition && !actor.proposedDynamics)
            continue;
        const auto next = actor.proposedDynamics
                              ? actor.proposedDynamics->motion.state.transform.translation
                              : *actor.actionPosition;
        auto hit = bodyAudit_->terrain(document.actors[i], actor.position, next);
        std::string code = "terrain_collision";
        for (std::size_t j = 0; !hit && j < actors_.size(); ++j) {
            if (i == j || !document.actors[j].enabled)
                continue;
            const auto& other = actors_[j];
            const auto otherNext =
                other.proposedDynamics
                    ? other.proposedDynamics->motion.state.transform.translation
                    : other.actionPosition.value_or(
                          other.position
                          + (other.runnable ? (other.reservation ? other.preferred
                                                                 : avoidanceRuntime_->solver()
                                                                       .velocity(other.avoidanceId)
                                                                       .value_or(Vec3{}))
                                                  * timeStep
                                            : Vec3{}));
            hit = BodyAudit::actors(document.actors[i],
                                    actor.position,
                                    next,
                                    document.actors[j],
                                    other.position,
                                    otherNext);
            if (hit)
                code = "actor_collision";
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
} // namespace bts_editor
