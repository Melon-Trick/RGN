#include <algorithm>
#include <cmath>
#include <cstddef>
#include <optional>
#include <utility>

#include <rgn_editor/action_session.h>
#include <rgn_editor/actors/runtime/admission.h>
#include <rgn_editor/retained_routing.h>
#include <rgn_editor/runner.h>
#include <rgn_editor/runner_continuation.h>
#include <rgn_editor/scene/document.h>

namespace rgn_editor {
bool Runner::rebuild(const Document& document,
                     const RunnerContinuation* continuation,
                     const RunnerRoutingCache* routing) {
    if (cohortPreparing_)
        return false;
    // A worker starts with an empty Runner and prepares a private candidate.
    // Replacing live state must additionally revalidate the captured observation
    // before cancellation or build work can touch its current execution owner.
    if (continuation && !actors_.empty() && !continuationCurrent(*continuation)) {
        message = "Reprise refusee : observations perimees ou execution engagee";
        return false;
    }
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
bool Runner::continuationReady() const {
    if (reservedActorContinuation_ || !continuationSupported_ || actors_.empty()
        || !std::isfinite(seconds) || seconds < 0 || intentBusy() || trafficBusy()
        || cohortPreparing_)
        return false;
    return std::all_of(actors_.begin(), actors_.end(), [](const auto& actor) {
        return (!actor.actions || actor.actions->canWait()) && actor.observedMovement().valid()
               && (!actor.model || actor.dynamics.motion.valid())
               && (actor.targets.empty() || actor.runnable);
    });
}
bool Runner::continuationCurrent(const RunnerContinuation& source) const {
    if (source.documentSource_ != documentSource_ || source.configuration_ != actorConfiguration_
        || source.seconds_ != seconds || source.sourceRevision_ != revision_
        || source.actors_.size() != actors_.size() || !continuationReady())
        return false;
    // C configuration bytes, N actors and T total targets: O(C+N+T) comparison,
    // O(1) auxiliary space.
    // No capture copy, build, callbacks, cancellation or ownership mutation.
    for (std::size_t i = 0; i < actors_.size(); ++i)
        if (!matchesActorObservation(actors_[i], source.actors_[i]))
            return false;
    return true;
}
std::optional<RunnerContinuation> Runner::continuation() const {
    if (!continuationReady())
        return {};
    RunnerContinuation result;
    result.configuration_ = actorConfiguration_;
    result.documentSource_ = documentSource_;
    result.seconds_ = seconds;
    result.sourceRevision_ = revision_;
    result.routing_ = routingCache();
    result.actors_.reserve(actors_.size());
    for (const auto& actor : actors_) {
        result.actors_.push_back(captureActorObservation(actor));
    }
    return result;
}
} // namespace rgn_editor
