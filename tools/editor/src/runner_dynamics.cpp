#include <beyond_the_stars/motion/models/navigation_motion_driver.h>

#include <cstddef>
#include <exception>
#include <stdexcept>

#include <bts_editor/actor_dynamics.h>
#include <bts_editor/document.h>
#include <bts_editor/run_report.h>
#include <bts_editor/runner.h>
namespace bts_editor {
bool Runner::proposeDynamics(const Document& document) {
    for (std::size_t i = 0; i < actors_.size(); ++i) {
        auto& actor = actors_[i];
        if (!actor.model || !actor.runnable || actor.parked || actor.reservation || actor.actions)
            continue;
        try {
            const auto target = avoidance_->velocity(actor.avoidanceId);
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
} // namespace bts_editor
