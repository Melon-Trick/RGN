#include <beyond_the_stars/motion/avoidance/physical_avoidance.h>

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <memory>

#include <bts_editor/actors/body.h>
#include <bts_editor/actors/runtime/motion_publication.h>
#include <bts_editor/reporting/run_report.h>
#include <bts_editor/runner.h>
#include <bts_editor/scene/document.h>
#include <bts_editor/timing.h>

namespace bts_editor {
using namespace beyond_the_stars;

// Avoidance has committed its own certified step. A later refusal halts the
// Runner and requires reset; it never publishes a partial actor-position frame here.
bool Runner::certifyActorFrame(const Document& document,
                               const IPhysicalAvoidance& physicalAvoidance,
                               std::chrono::steady_clock::time_point started) {
    // Validate the entire candidate frame before publishing any actor position.
    // A rejected step halts the session: ORCA state must be reset before resuming.
    for (auto& actor : actors_) {
        if (!actor.runnable)
            continue;
        const auto support =
            certifyActorSupport(actor, avoidanceRuntime_->solver(), physicalAvoidance, timeStep);
        if (support.status == ActorSupportStatus::missingVelocity)
            return false;
        if (support.status == ActorSupportStatus::outsideSupport) {
            for (auto& stopped : actors_)
                if (!stopped.model)
                    stopped.velocity = {};
            actor.status = "Arret : sortie du support";
            ++blockedSteps;
            halted_ = true;
            message = "Pas refuse hors support : reset necessaire";
            const auto index = static_cast<std::size_t>(&actor - actors_.data());
            report_.agents[index].navigation = RunVerdict::failed;
            fail(index, "support_exit", actor.status, support.next);
            report_.stopped = true;
            stepMs = elapsedMilliseconds(started);
            return false;
        }
    }
    return validateDrivenBodies(document);
}
// Keep publication order, host synchronization, terminal policy and trail sampling together.
bool Runner::commitActorFrame(const IPhysicalAvoidance& physicalAvoidance) {
    for (auto& actor : actors_) {
        if (!actor.runnable)
            continue;
        if (!publishActorMotion(actor, avoidanceRuntime_->solver(), physicalAvoidance, timeStep))
            return false;
    }
    return true;
}
bool Runner::finishActorFrame(const Document& document,
                              std::chrono::steady_clock::time_point started) {
    const auto* physicalAvoidance = queryPhysicalAvoidance(avoidanceRuntime_->solver());
    if (!physicalAvoidance) {
        message = "Capacite d'evitement physique indisponible";
        return false;
    }
    if (!proposeDynamics(document))
        return false;
    if (!certifyActorFrame(document, *physicalAvoidance, started))
        return false;
    if (!commitActorFrame(*physicalAvoidance))
        return false;
    for (std::size_t i = 0; i < actors_.size(); ++i)
        for (std::size_t j = i + 1; j < actors_.size(); ++j) {
            if (!document.actors[i].enabled || !document.actors[j].enabled)
                continue;
            const auto delta = (actors_[i].position + actors_[i].avoidanceOffset)
                               - (actors_[j].position + actors_[j].avoidanceOffset);
            const auto direction = delta.length() > 0 ? delta.normalized() : Vec3{1, 0, 0};
            const auto& first = document.actors[i];
            const auto& second = document.actors[j];
            const auto separation =
                delta.length()
                - actorCollisionShape(first.body, first.profile.radius, first.profile.height)
                      .supportRadius(direction)
                - actorCollisionShape(second.body, second.profile.radius, second.profile.height)
                      .supportRadius(direction * -1);
            minimumSeparation = std::min(minimumSeparation, separation);
        }
    seconds += timeStep;
    auditFrame(document, false);
    timeline_.record(actors_, report_.steps, seconds);
    stepMs = elapsedMilliseconds(started);
    return true;
}
} // namespace bts_editor
