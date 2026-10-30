#include <rgn/motion/control/movement_preparation.h>
#include <rgn/motion/control/navigation_motion_schedule.h>

#include <algorithm>
#include <exception>
#include <iostream>
#include <vector>

#include <rgn_editor/coordination/arrival/rested_retarget.h>

#include "stationary_guidance_fixture.h"

namespace {
using namespace stationary_guidance_test;
using Mode = MovementPredictionMode;
void grant(Fixture& f, bool reverse = false) {
    f.document.arrivalPlacement.guidancePredictionModes =
        reverse ? std::vector{Mode::brakingPrefix, Mode::tracking}
                : std::vector{Mode::tracking, Mode::brakingPrefix};
}
void agreement() {
    for (float scale : {.5F, 1.F, 2.F})
        for (bool transform : {false, true})
            for (bool order : {false, true}) {
                Fixture f(scale, transform, order);
                grant(f, order);
                const auto initial = f.actors[f.mover].observedMovement();
                const auto sourceMode = f.document.actors[f.mover].controller.predictionMode;
                auto owner = makeStationaryArrivalGuidance(f.document.arrivalPlacement);
                owner->update(f.document, f.actors, 1.F / 60, true);
                const auto& audit = owner->audit();
                require(audit.publications == 1 && audit.lastPreparation
                            && audit.lastPreparation->status == MovementPreparationStatus::success
                            && audit.preparationForecastSteps > 0
                            && audit.preparationModeAttempts > 0,
                        "authorized native preparation publishes one complete cohort");
                const auto& actor = f.actors[f.mover];
                require(actor.position == initial.position && actor.velocity == initial.velocity
                            && actor.controller.predictionMode() == *audit.lastPreparation->selected
                            && f.document.actors[f.mover].controller.predictionMode == sourceMode,
                        "initial observation and authored configuration survive selection");
                NavigationMotionScheduleSettings settings;
                settings.step(1.F / 60).hold(0).steps(
                    f.document.avoidanceIntents.settings.maximumForecastSteps);
                const auto replay = buildMotionSchedule(actor.controller, initial, settings);
                require(replay.status == PathStatus::success,
                        "the published initial controller reproduces a completed native forecast");
                require(audit.brakingForecastSteps + audit.preparationForecastSteps
                            <= f.document.avoidanceIntents.settings.maximumForecastSteps,
                        "one cohort allowance includes braking and every trial");
            }
}
void finalGrantGate() {
    for (bool order : {false, true}) {
        Fixture reference(1, false, order);
        grant(reference);
        reference.ground->stampCalls = 0;
        auto baseline = makeStationaryArrivalGuidance(reference.document.arrivalPlacement);
        baseline->update(reference.document, reference.actors, 1.F / 60, true);
        require(baseline->audit().publications == 1, "grant gate positive reference");
        const auto lastStamp = reference.ground->stampCalls.load();
        for (bool reorder : {false, true}) {
            Fixture f(1, false, order);
            grant(f);
            auto original = f.actors[f.mover].controller.motionPlan()->sharedPath();
            f.ground->stampCalls = 0;
            f.ground->onStamp = [&] {
                if (f.ground->stampCalls == lastStamp) {
                    if (reorder)
                        std::ranges::reverse(*f.document.arrivalPlacement.guidancePredictionModes);
                    else
                        f.document.arrivalPlacement.guidancePredictionModes.reset();
                }
            };
            auto owner = makeStationaryArrivalGuidance(f.document.arrivalPlacement);
            owner->update(f.document, f.actors, 1.F / 60, true);
            require(f.ground->stampCalls == lastStamp && owner->audit().publications == 0
                        && owner->audit().status == PathStatus::invalidRequest
                        && owner->audit().preparationForecastSteps > 0
                        && f.actors[f.mover].controller.motionPlan()->sharedPath() == original
                        && !f.actors[f.mover].controller.isBraking(),
                    "the final source oracle cannot revoke/reorder a grant and publish a prefix");
        }
    }
}
void quotas() {
    for (bool bytes : {false, true}) {
        Fixture f;
        grant(f);
        auto original = f.actors[f.mover].controller.motionPlan()->sharedPath();
        if (bytes)
            f.document.arrivalPlacement.maximumPreparationBytes = 1;
        else
            f.document.avoidanceIntents.settings.maximumForecastSteps = 1;
        auto owner = makeStationaryArrivalGuidance(f.document.arrivalPlacement);
        owner->update(f.document, f.actors, 1.F / 60, true);
        require(owner->audit().status == PathStatus::budgetExceeded
                    && owner->audit().publications == 0
                    && f.actors[f.mover].controller.motionPlan()->sharedPath() == original,
                "memory/physical refusal keeps the original cohort");
        if (!bytes)
            require(owner->audit().preparationForecastSteps == 1
                        && owner->audit().preparationModeAttempts == 1,
                    "exhausted shared steps forbid a second authorized trial");
        owner->update(f.document, f.actors, 1.F / 60, true);
        require(owner->audit().attempts == 1, "a refused preparation is never blindly restarted");
    }
}
void grantAcrossFrames() {
    for (bool revoke : {false, true}) {
        Fixture f;
        grant(f, true);
        auto& actor = f.actors[f.mover];
        actor.velocity = {.1F, 0, 0};
        auto owner = makeStationaryArrivalGuidance(f.document.arrivalPlacement);
        owner->update(f.document, f.actors, 1.F / 60, true);
        require(owner->audit().phase == RestedRetargetPhase::braking
                    && owner->audit().brakingForecastSteps > 0 && !owner->audit().lastPreparation,
                "the grant is captured before braking and no replacement is prepared while moving");
        if (revoke)
            f.document.arrivalPlacement.guidancePredictionModes.reset();
        // Supply a later exact-rest host observation. This unit verifies ownership
        // across update frames; it is not a simulation of the intervening physics.
        actor.velocity = actor.acceleration = {};
        owner->update(f.document, f.actors, 1.F / 60, true);
        require(owner->audit().publications == (revoke ? 0U : 1U),
                "captured mode order survives braking frames and late revocation cannot publish");
        if (!revoke)
            require(actor.controller.predictionMode() == Mode::brakingPrefix,
                    "the original first authorized mode remains selected after braking");
    }
}
void assignedRegionEligibility() {
    for (bool reverse : {false, true}) {
        Fixture f(1, false, reverse);
        // The observed position lies inside the broad user region but outside its
        // startup-assigned subregion. Guidance preserves that assigned endpoint.
        f.document.actors[f.mover].controller.arrivalRadius(20);
        grant(f);
        const auto target = f.actors[f.mover].arrivalSubset;
        const auto position = f.actors[f.mover].position;
        auto owner = makeStationaryArrivalGuidance(f.document.arrivalPlacement);
        owner->update(f.document, f.actors, 1.F / 60, true);
        require(owner->audit().publications == 1 && f.actors[f.mover].position == position
                    && f.actors[f.mover].arrivalSubset->position == target->position
                    && f.actors[f.mover].arrivalSubset->tolerance == target->tolerance,
                "inside the broad original region is not completion of an assigned subregion");
    }
}
void collectiveRollback() {
    Fixture reference;
    reference.document.arrivalPlacement.guidancePredictionModes = std::vector{Mode::brakingPrefix};
    auto positive = makeStationaryArrivalGuidance(reference.document.arrivalPlacement);
    positive->update(reference.document, reference.actors, 1.F / 60, true);
    require(positive->audit().publications == 1, "cohort quota reference");
    const auto firstSteps = positive->audit().preparationForecastSteps;
    Fixture f;
    f.document.arrivalPlacement.guidancePredictionModes = std::vector{Mode::brakingPrefix};
    f.document.avoidanceIntents.settings.maximumForecastSteps = firstSteps + 1;
    f.document.actors.push_back(f.document.actors[f.mover]);
    auto& added = f.actors.emplace_back();
    added.position = {-4, 2, 0};
    added.avoidanceOffset = f.actors[f.mover].avoidanceOffset;
    added.targets = {{4, 2, 0}};
    added.arrivalSubset = NavigationArrivalSubset{added.targets.front(), .1F};
    added.groundProvider = f.actors[f.mover].groundProvider;
    added.runnable = true;
    const auto& def = f.document.actors.back();
    added.controller = MovementController(def.profile, def.controller);
    Path path;
    path.points = {{added.position}, {added.targets.front()}};
    require(added.controller.setMotionPlan(MotionPlan::buildConstrained(
                std::move(path), f.ground, 0, def.controller.motionPlan)),
            "second pending source");
    for (unsigned frame = 0; frame < 240; ++frame)
        static_cast<void>(added.controller.update(added.observedMovement(), 1.F / 60));
    auto first = f.actors[f.mover].controller.motionPlan()->sharedPath();
    auto second = added.controller.motionPlan()->sharedPath();
    auto owner = makeStationaryArrivalGuidance(f.document.arrivalPlacement);
    owner->update(f.document, f.actors, 1.F / 60, true);
    require(
        owner->audit().status == PathStatus::budgetExceeded && owner->audit().publications == 0
            && owner->audit().preparationForecastSteps == firstSteps + 1
            && owner->audit().preparationModeAttempts == 2
            && f.actors[f.mover].controller.motionPlan()->sharedPath() == first
            && added.controller.motionPlan()->sharedPath() == second,
        "a later member receives only the remaining quota and rolls back every staged controller");
}
} // namespace
int main() try {
    agreement();
    assignedRegionEligibility();
    finalGrantGate();
    quotas();
    grantAcrossFrames();
    collectiveRollback();
    std::cout << "Studio ordered preparation, grants, quotas and collective rollback passed\n";
} catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
}
