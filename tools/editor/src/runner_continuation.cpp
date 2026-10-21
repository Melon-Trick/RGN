#include <cmath>
#include <optional>
#include <utility>

#include <rgn_editor/retained_routing.h>
#include <rgn_editor/runner.h>
#include <rgn_editor/runner_continuation.h>
#include <rgn_editor/scene/document.h>

namespace rgn_editor {
bool Runner::rebuild(const Document& document,
                     const RunnerContinuation* continuation,
                     const RunnerRoutingCache* routing) {
    if (stationaryCohortPreparing_)
        return false;
    cancelIntentStep();
    Runner candidate(models_);
    candidate.asynchronousTraffic_ = asynchronousTraffic_;
    candidate.asynchronousIntents_ = asynchronousIntents_;
    candidate.routingSeeds_ = routing        ? *routing
                              : continuation ? continuation->routing_
                                             : routingCache();
    const bool rebuilt = candidate.rebuildPrepared(document, continuation);
    candidate.routingSeeds_.clear();
    if (continuation && (!rebuilt || candidate.report().failed())) {
        message = candidate.report().error.empty() ? candidate.message : candidate.report().error;
        for (const auto& actor : candidate.report().agents)
            if (actor.failure) {
                message = actor.failure->explanation;
                break;
            }
        return false;
    }
    *this = std::move(candidate);
    return rebuilt;
}
std::optional<RunnerContinuation> Runner::continuation() const {
    if (reservedActorContinuation_ || !continuationSupported_ || actors_.empty()
        || !std::isfinite(seconds) || seconds < 0)
        return {};
    RunnerContinuation result;
    result.configuration_ = actorConfiguration_;
    result.seconds_ = seconds;
    result.routing_ = routingCache();
    result.actors_.reserve(actors_.size());
    for (const auto& actor : actors_) {
        if ((actor.actions && !actor.actions->canWait()) || !actor.observedMovement().valid()
            || (actor.model && !actor.dynamics.motion.valid())
            || (!actor.targets.empty() && !actor.runnable))
            return {};
        result.actors_.push_back({actor.observedMovement(),
                                  actor.targets,
                                  actor.targetIndex,
                                  actor.completedLegs,
                                  actor.completedCycles,
                                  actor.waitRemaining,
                                  actor.arrived,
                                  actor.parked,
                                  actor.formationSlot});
        result.actors_.back().completedActions =
            actor.previousActions + (actor.actions ? actor.actions->completedActions() : 0);
        if (actor.model)
            result.actors_.back().dynamics = actor.dynamics;
    }
    return result;
}
} // namespace rgn_editor
