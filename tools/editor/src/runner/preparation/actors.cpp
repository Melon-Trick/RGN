#include <beyond_the_stars/navigation/foundation/navigation_domain.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>

#include <cstddef>
#include <memory>
#include <utility>

#include <bts_editor/actors/behavior/behavior.h>
#include <bts_editor/actors/runtime/admission.h>
#include <bts_editor/reporting/run_report.h>
#include <bts_editor/runner.h>
#include <bts_editor/runner_continuation.h>

#include "bts_editor/actors/runtime/actor_state.h"
#include "bts_editor/navigation/build.h"
#include "bts_editor/scene/document.h"
namespace bts_editor {
using namespace beyond_the_stars;
void Runner::initializeActors(const Document& document, const RunnerContinuation* continuation) {
    for (const auto& definition : document.actors) {
        ActorState state;
        state.groundProvider =
            navigation_.ground && definition.navigationDomain == navigation_domains::ground
                ? (navigation_.agentGround.at(actors_.size())
                       ? navigation_.agentGround.at(actors_.size())->provider
                       : navigation_.ground)
                : nullptr;
        state.position = definition.start;
        if (definition.enabled)
            state.targets = behaviorTargets(definition.behavior, definition.start, definition.goal);
        if (continuation) {
            const auto& observed = continuation->actors_[actors_.size()];
            restoreActorObservation(state, observed);
        }
        actors_.push_back(std::move(state));
    }
}
void Runner::planActors(const Document& document, const RunnerContinuation* continuation) {
    for (std::size_t i = 0; i < actors_.size(); ++i) {
        auto& state = actors_[i];
        const auto& definition = document.actors[i];
        if (!definition.enabled) {
            state.status = "Desactive";
            continue;
        }
        if (state.targets.empty())
            state.status = "Immobile";
        else
            static_cast<void>(planLeg(state, definition, document, continuation == nullptr));
        admitActorModel(state, definition, models_.get(), continuation != nullptr);
        if (continuation) {
            state.arrived = continuation->actors_[i].arrived;
            state.parked = continuation->actors_[i].parked;
        }
    }
}
} // namespace bts_editor
