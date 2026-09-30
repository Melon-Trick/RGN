#include <beyond_the_stars/navigation/ground/ground_navigation_provider.h>
#include <beyond_the_stars/planning/coordination/navigation_congestion.h>

#include <cstddef>
#include <memory>

#include <bts_editor/reporting/run_report.h>
#include <bts_editor/runner.h>
#include <bts_editor/runner_continuation.h>

#include "bts_editor/actors/runtime/actor_state.h"
#include "bts_editor/navigation/build.h"
#include "bts_editor/scene/document.h"

namespace bts_editor {
using namespace beyond_the_stars;
bool Runner::initializeTraffic(const Document& document) {
    if (document.trafficEnabled) {
        if (!document.trafficSettings.valid()) {
            message = "Configuration de trafic invalide";
            return false;
        }
        traffic_ = std::make_shared<NavigationCongestion>(document.trafficSettings);
        if (!collectTraffic(document))
            return false;
    }
    return true;
}
bool Runner::admitGroup(const Document& document, bool continued) {
    if (!prepareFormation(document)) {
        resetReport(document);
        halted_ = true;
        report_.stopped = true;
        report_.error = message;
        return false;
    }
    for (std::size_t i = 0; i < actors_.size(); ++i) {
        auto& state = actors_[i];
        if (document.actors[i].enabled
            && !registerAvoidance(state, document.actors[i], state.runnable && !state.parked)) {
            message = "Creation avoidance refusee";
            return false;
        }
        state.trail.push_back(state.position);
    }
    if (navigation_.ground)
        navigation_.debug = navigation_.ground->debugSnapshot();
    message = "Navigation reconstruite";
    resetReport(document);
    timeline_.clear();
    bool reserved = prepareReservations(document, continued);
    while (!reserved && nextFormation(document)) {
        halted_ = false;
        resetReport(document);
        reserved = prepareReservations(document, continued);
    }
    formationMatching_.reset();
    if (!reserved && !report_.failed())
        return false;
    timeline_.record(actors_, report_.steps, seconds);
    return true;
}
} // namespace bts_editor
