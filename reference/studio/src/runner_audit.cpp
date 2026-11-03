#include <rgn/motion/following/navigation_progress_monitor.h>

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <exception>
#include <string>
#include <utility>

#include <rgn_editor/body_audit.h>
#include <rgn_editor/reporting/run_report.h>
#include <rgn_editor/runner.h>
#include <rgn_editor/scene/document.h>
#include <rgn_editor/timing.h>

namespace rgn_editor {
void Runner::fail(std::size_t index,
                  RunFailureCode code,
                  std::string explanation,
                  Vec3 position,
                  float penetration) {
    auto& actor = report_.agents.at(index);
    if (!actor.failure)
        actor.failure = RunFailure{
            std::move(code), std::move(explanation), report_.steps, seconds, position, penetration};
}
void Runner::resetReport(const Document& document) {
    report_ = {};
    report_.startSeconds = seconds;
    report_.agents.resize(actors_.size());
    for (std::size_t i = 0; i < actors_.size(); ++i) {
        auto& report = report_.agents[i];
        const auto& actor = actors_[i];
        report.lastPosition = actor.position;
        report.lastVelocity = actor.velocity;
        report.lastAcceleration = actor.acceleration;
        if (!document.actors[i].enabled || actor.targets.empty())
            continue;
        report.navigation = actor.runnable ? RunVerdict::running : RunVerdict::failed;
        if (!actor.runnable)
            fail(i,
                 actor.planningFailure.empty()
                     ? RunFailureCode(RunFailureKind::routeUnavailable)
                     : RunFailureCode::fromExternal(actor.planningFailure),
                 actor.status,
                 actor.position);
    }
    auditFrame(document, true);
    // Admission is independent of the UI's optional pause-on-failure setting.
    // Audit the final projected poses, including idle actors and every actor pair,
    // before allowing ORCA to publish even its first candidate frame.
    halted_ = !report_.error.empty();
    for (std::size_t i = 0; i < actors_.size(); ++i) {
        auto& actor = actors_[i];
        auto& report = report_.agents[i];
        if (!document.actors[i].enabled
            || (!report.bodyFailed && actor.position.finite() && actor.velocity.finite()))
            continue;
        halted_ = true;
        actor.runnable = false;
        actor.velocity = actor.preferred = {};
        actor.status = "Depart invalide : replacer l'agent ou modifier son gabarit";
        report.navigation = RunVerdict::failed;
    }
    if (halted_) {
        report_.stopped = true;
        message = "Depart refuse : corriger la pose initiale puis reconstruire";
    }
}
void Runner::auditFrame(const Document& document, bool initial) {
    const auto started = std::chrono::steady_clock::now();
    if (!initial)
        ++report_.steps;
    try {
        for (std::size_t i = 0; i < actors_.size(); ++i) {
            const auto& state = actors_[i];
            const auto& definition = document.actors[i];
            auto& actor = report_.agents[i];
            if (!definition.enabled)
                continue;
            if (!state.position.finite() || !state.velocity.finite()) {
                fail(i,
                     RunFailureKind::nonFiniteState,
                     "Position ou vitesse non finie",
                     state.position);
                continue;
            }
            if (state.parked && state.arrived && actor.navigation != RunVerdict::failed) {
                actor.navigation = RunVerdict::succeeded;
                if (!actor.arrivalSeconds)
                    actor.arrivalSeconds = seconds;
            }
            if (!state.targets.empty() && !state.runnable) {
                actor.navigation = RunVerdict::failed;
                fail(i,
                     state.planningFailure.empty()
                         ? RunFailureCode(RunFailureKind::routeUnavailable)
                         : RunFailureCode::fromExternal(state.planningFailure),
                     state.status,
                     state.position);
            }
            if (state.movementProgress().status == rgn::NavigationProgressStatus::stalled) {
                actor.navigation = RunVerdict::failed;
                fail(i,
                     RunFailureKind::stalled,
                     "Progression bloquee selon le controleur natif",
                     state.position);
            }
            if (!initial) {
                actor.distance += (state.position - actor.lastPosition).length();
                actor.maximumSpeed = std::max(actor.maximumSpeed, state.velocity.length());
                const auto acceleration = (state.velocity - actor.lastVelocity) / timeStep;
                actor.maximumAcceleration =
                    std::max(actor.maximumAcceleration, acceleration.length());
                actor.maximumJerk = std::max(
                    actor.maximumJerk, (acceleration - actor.lastAcceleration).length() / timeStep);
                actor.lastAcceleration = acceleration;
                if (state.reservation && state.controller.isBraking()) {
                    actor.reservedBrakingSeconds += timeStep;
                    actor.currentSlowSeconds = 0;
                } else if (state.runnable && !state.arrived && !state.targets.empty()) {
                    actor.activeSeconds += timeStep;
                    const bool slow =
                        state.velocity.length() < definition.profile.maximumSpeed * .2F
                        && (state.executionGoal() - state.position).length()
                               > definition.controller.slowdownDistance;
                    actor.currentSlowSeconds = slow ? actor.currentSlowSeconds + timeStep : 0;
                    if (slow)
                        actor.slowSeconds += timeStep;
                    actor.longestSlowSeconds =
                        std::max(actor.longestSlowSeconds, actor.currentSlowSeconds);
                }
            }
            if (bodyAudit_) {
                ++actor.bodyChecks;
                if (const auto hit =
                        bodyAudit_->terrain(definition, actor.lastPosition, state.position)) {
                    actor.bodyFailed = true;
                    fail(i,
                         RunFailureKind::terrainCollision,
                         initial ? "Depart invalide : le corps chevauche le terrain source"
                                 : "Le corps traverse le terrain source",
                         hit->position,
                         hit->penetration);
                }
                for (std::size_t j = i + 1; j < actors_.size(); ++j) {
                    if (!document.actors[j].enabled)
                        continue;
                    if (const auto hit = BodyAudit::actors(definition,
                                                           actor.lastPosition,
                                                           state.position,
                                                           document.actors[j],
                                                           report_.agents[j].lastPosition,
                                                           actors_[j].position)) {
                        actor.bodyFailed = true;
                        report_.agents[j].bodyFailed = true;
                        fail(i,
                             RunFailureKind::actorCollision,
                             (initial ? "Depart invalide : chevauchement avec l'agent "
                                      : "Collision avec l'agent ")
                                 + std::to_string(j + 1),
                             hit->position,
                             hit->penetration);
                        fail(j,
                             RunFailureKind::actorCollision,
                             (initial ? "Depart invalide : chevauchement avec l'agent "
                                      : "Collision avec l'agent ")
                                 + std::to_string(i + 1),
                             hit->position,
                             hit->penetration);
                    }
                }
            }
        }
        for (std::size_t i = 0; i < actors_.size(); ++i) {
            report_.agents[i].lastPosition = actors_[i].position;
            report_.agents[i].lastVelocity = actors_[i].velocity;
        }
    } catch (const std::exception& error) {
        report_.error = error.what();
    }
    report_.auditMs = elapsedMilliseconds(started);
}
} // namespace rgn_editor
