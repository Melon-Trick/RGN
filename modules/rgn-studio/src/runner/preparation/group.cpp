#include <rgn/navigation/ground/ground_navigation_provider.h>
#include <rgn/planning/coordination/navigation_congestion.h>

#include <cstddef>
#include <memory>

#include <rgn_editor/reporting/run_report.h>
#include <rgn_editor/runner.h>
#include <rgn_editor/runner_continuation.h>

#include "rgn_editor/actors/runtime/actor_state.h"
#include "rgn_editor/navigation/build.h"
#include "rgn_editor/scene/document.h"

namespace rgn_editor {
using namespace rgn;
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
    if (!admitReservedExecution(document)) {
        resetReport(document);
        halted_ = true;
        report_.stopped = true;
        report_.error = message;
        return false;
    }
    if (document.formation.enabled && document.formation.moving
        && document.publicationWorkspaceBytes) {
        resetReport(document);
        halted_ = true;
        report_.stopped = true;
        message = "Budget de publication des acteurs non pris en charge par les formations mobiles";
        report_.error = message;
        return false;
    }
    if (!prepareArrivalPlacement(document) || !prepareFormation(document)) {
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
        if (state.trail.size() < document.maximumTrailPoints)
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
    if (!prepareReservedExecution(document)) {
        halted_ = true;
        report_.stopped = true;
        report_.error = message;
        return false;
    }
    timeline_.record(actors_, report_.steps, seconds);
    return true;
}
} // namespace rgn_editor
