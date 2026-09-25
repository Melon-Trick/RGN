#include <cmath>
#include <optional>
#include <utility>

#include <bts_editor/document.h>
#include <bts_editor/runner.h>
#include <bts_editor/runner_continuation.h>

namespace bts_editor {
bool Runner::rebuild(const Document& document, const RunnerContinuation* continuation) {
    if (!continuation)
        return rebuildPrepared(document, nullptr);
    Runner candidate(models_);
    if (!candidate.rebuildPrepared(document, continuation) || candidate.report().failed()) {
        message = candidate.report().error.empty() ? candidate.message : candidate.report().error;
        for (const auto& actor : candidate.report().agents)
            if (actor.failure) {
                message = actor.failure->explanation;
                break;
            }
        return false;
    }
    *this = std::move(candidate);
    return true;
}
std::optional<RunnerContinuation> Runner::continuation() const {
    if (!continuationSupported_ || actors_.empty() || !std::isfinite(seconds) || seconds < 0)
        return {};
    RunnerContinuation result;
    result.configuration_ = actorConfiguration_;
    result.seconds_ = seconds;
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
} // namespace bts_editor
