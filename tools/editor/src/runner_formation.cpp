#include <beyond_the_stars/motion/control/navigation_motion_schedule.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/coordination/navigation_formation.h>
#include <beyond_the_stars/planning/coordination/navigation_reservations.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <limits>
#include <memory>
#include <utility>
#include <vector>

#include <bts_editor/actors/body.h>
#include <bts_editor/runner.h>
#include <bts_editor/timing.h>

#include "bts_editor/actors/dynamics.h"
#include "bts_editor/actors/behavior/behavior.h"
#include "bts_editor/scene/document.h"

namespace bts_editor {
using namespace beyond_the_stars;
bool Runner::prepareFormation(const Document& document) {
    formationMatching_.reset();
    formationEvaluationOffset_ = 0;
    formationResult = {};
    formationTargets.clear();
    formationCosts.clear();
    formationAgents.clear();
    formationMs = 0;
    formationFailedAgent = formationFailedSlot = 0;
    formationForecastSteps = 0;
    const auto& program = document.formation;
    if (!program.enabled || program.moving)
        return true;
    const auto started = std::chrono::steady_clock::now();
    const auto rejected = [&](PathStatus status, const char* reason) {
        formationResult.status = status;
        formationResult.assignments.clear();
        formationResult.totalCost = 0;
        formationMs = elapsedMilliseconds(started);
        message = reason;
        return false;
    };
    if (!document.reservationsEnabled || !document.reservationRecovery.valid()
        || document.reservationRecovery.braking || !program.settings.valid()
        || !program.frame.valid())
        return rejected(PathStatus::invalidRequest,
                        "Formation : reservations de mouvement requises");
    std::vector<std::size_t> indices;
    std::vector<NavigationFormationAgent> agents;
    float radius{};
    for (std::size_t i = 0; i < actors_.size(); ++i) {
        const auto& definition = document.actors[i];
        const auto& actor = actors_[i];
        if (!definition.enabled || definition.behavior.kind == BehaviorKind::idle)
            continue;
        if (definition.behavior.kind != BehaviorKind::once)
            return rejected(PathStatus::invalidRequest, "Formation : trajets simples requis");
        if (agents.size() >= program.settings.maximumAgents)
            return rejected(PathStatus::budgetExceeded, "Formation : plafond d'agents");
        const float navigationRadius = bodyClearanceRadius(definition.body,
                                                           definition.profile.radius,
                                                           definition.profile.height,
                                                           static_cast<bool>(actor.groundProvider));
        const float body = reservationBodyRadius(definition.body,
                                                 definition.profile.radius,
                                                 definition.profile.height,
                                                 navigationRadius)
                           + document.reservationRecovery.trackingMargin;
        agents.push_back(
            {i + 1, actor.position, body, definition.profile.maximumSpeed, actor.formationSlot});
        indices.push_back(i);
        formationAgents.push_back(i + 1);
        radius = std::max(radius, body);
    }
    if (agents.empty())
        return rejected(PathStatus::invalidRequest, "Formation : aucun agent mobile");
    auto slots = program.slots;
    NavigationFormationLayout layout;
    layout.shape = program.settings.shape;
    if (program.settings.shape != NavigationFormationShape::custom) {
        layout = generateFormationLayout(agents.size(), radius, program.frame, program.settings);
        if (layout.status != PathStatus::success)
            return rejected(layout.status, "Formation : disposition refusee");
        slots = std::move(layout.slots);
    }
    if (slots.size() < agents.size())
        return rejected(PathStatus::noPath, "Formation : nombre de places insuffisant");
    if (slots.size() > program.settings.maximumSlots
        || slots.size()
               > (program.settings.maximumEvaluations - layout.evaluations) / agents.size())
        return rejected(PathStatus::budgetExceeded, "Formation : plafond de paires");
    formationTargets = slots;
    auto& costs = formationCosts;
    costs.assign(agents.size() * slots.size(), std::numeric_limits<double>::infinity());
    const auto consumed = layout.evaluations + costs.size();
    formationResult.evaluations = consumed;
    const auto prepare = [&](std::size_t row, const NavigationFormationSlot& slot) {
        const auto index = indices[row];
        const auto& live = actors_[index];
        ActorState candidate;
        candidate.position = live.position;
        candidate.velocity = live.velocity;
        candidate.acceleration = live.acceleration;
        candidate.dynamics = live.dynamics;
        candidate.physicalSupport = live.physicalSupport;
        candidate.model = live.model;
        candidate.groundProvider = live.groundProvider;
        candidate.formationSlot = slot.id;
        candidate.targets = {slot.position};
        static_cast<void>(planLeg(candidate, document.actors[index], document, false));
        return candidate;
    };
    for (std::size_t row = 0; row < agents.size(); ++row)
        for (std::size_t column = 0; column < slots.size(); ++column) {
            const auto& slot = slots[column];
            formationFailedAgent = agents[row].id;
            formationFailedSlot = slot.id;
            if (!slot.valid())
                return rejected(PathStatus::invalidRequest, "Formation : place invalide");
            if (slot.clearance < agents[row].radius)
                continue;
            auto candidate = prepare(row, slot);
            if (candidate.route.status != PathStatus::success
                && candidate.route.status != PathStatus::noPath
                && candidate.route.status != PathStatus::partial)
                return rejected(candidate.route.status, "Formation : recherche refusee");
            if (!candidate.runnable)
                continue;
            const auto settings = NavigationMotionScheduleSettings{}
                                      .step(timeStep)
                                      .steps(document.reservationRecovery.maximumSteps)
                                      .hold(document.reservationRecovery.goalHoldSeconds);
            const auto forecast =
                candidate.reservationSchedule(document.actors[indices[row]], settings);
            formationForecastSteps = forecast.steps;
            if (forecast.status == PathStatus::noPath)
                continue;
            if (forecast.status != PathStatus::success)
                return rejected(forecast.status, "Formation : prevision refusee");
            if (!forecast.points.empty()
                && distance(forecast.terminal.position, slot.position)
                       <= document.actors[indices[row]].controller.waypointTolerance)
                costs[row * slots.size() + column] = forecast.points.back().seconds;
        }
    if (consumed >= program.settings.maximumEvaluations)
        return rejected(PathStatus::budgetExceeded, "Formation : plafond d'affectation");
    auto settings = program.settings;
    settings.layout(NavigationFormationShape::custom)
        .evaluations(settings.maximumEvaluations - consumed);
    formationMatching_ = std::make_unique<NavigationFormation>(settings);
    auto& matching = *formationMatching_;
    formationEvaluationOffset_ = consumed;
    if (!matching.frame(program.frame) || !matching.slots(slots) || !matching.costs(costs))
        return rejected(PathStatus::invalidRequest, "Formation : configuration refusee");
    for (const auto& agent : agents)
        if (!matching.add(agent))
            return rejected(PathStatus::invalidRequest, "Formation : agent invalide");
    if (!matching.execute())
        return rejected(PathStatus::invalidRequest, "Formation : affectation indisponible");
    formationResult = *matching.result();
    formationResult.evaluations += consumed;
    formationResult.shape = layout.shape;
    formationResult.columns = layout.columns;
    formationResult.narrowed = layout.narrowed;
    formationFailedAgent = formationFailedSlot = 0;
    formationForecastSteps = 0;
    if (formationResult.status != PathStatus::success)
        return rejected(formationResult.status, "Formation : aucune affectation accessible");
    const auto applied = applyFormation(document);
    formationMs = elapsedMilliseconds(started);
    return applied;
}
bool Runner::nextFormation(const Document& document) {
    if (!formationMatching_ || document.formation.settings.maximumAssignments == 1
        || !std::ranges::any_of(actors_, [](const auto& actor) {
               const auto& conflict = actor.reservationResult;
               return conflict.status == ReservationStatus::conflict
                      || (conflict.status == ReservationStatus::budgetExceeded
                          && conflict.otherAgent != 0);
           }))
        return false;
    const auto started = std::chrono::steady_clock::now();
    if (!formationMatching_->next())
        return false;
    const auto shape = formationResult.shape;
    const auto columns = formationResult.columns;
    const auto narrowed = formationResult.narrowed;
    formationResult = *formationMatching_->result();
    formationResult.evaluations += formationEvaluationOffset_;
    formationResult.shape = shape;
    formationResult.columns = columns;
    formationResult.narrowed = narrowed;
    const bool applied = formationResult.status == PathStatus::success && applyFormation(document);
    formationMs += elapsedMilliseconds(started);
    return applied;
}
bool Runner::applyFormation(const Document& document) {
    // This runner is the worker-owned candidate scene. Live publication happens only after
    // the complete group has passed physical reservation admission and SceneJob publication.
    for (const auto& assignment : formationResult.assignments) {
        const auto index = static_cast<std::size_t>(assignment.agent - 1);
        auto& actor = actors_[index];
        actor.targets = {assignment.position};
        actor.targetIndex = 0;
        actor.formationSlot = assignment.slot;
        actor.parked = actor.arrived = false;
        if (!planLeg(actor, document.actors[index], document, false)) {
            formationResult.status =
                actor.route.status == PathStatus::success ? PathStatus::noPath : actor.route.status;
            message = "Formation : route finale refusee";
            return false;
        }
    }
    formationFailedAgent = formationFailedSlot = 0;
    formationForecastSteps = 0;
    return true;
}
} // namespace bts_editor
