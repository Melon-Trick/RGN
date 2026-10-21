#pragma once

#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/motion/control/movement_prediction_mode.h>
#include <rgn/motion/control/movement_preparation.h>
#include <rgn/motion/control/reserved_movement_continuation.h>
#include <rgn/motion/control/stationary_cohort_preparation.h>
#include <rgn/planning/coordination/navigation_reservations.h>
#include <rgn/planning/core/query_options.h>

#include <array>
#include <iostream>
#include <memory>

#include <rgn_editor/avoidance_intents.h>
#include <rgn_editor/coordination/cohorts/cohort_publication.h>

#include "assertions.h"
#include "stationary_guidance_fixture.h"

namespace cohort_publication_test {
using namespace rgn;
using namespace rgn_editor;
using editor_tests::require;
inline void frozenGrantCase(float scale, unsigned mutation) {
    stationary_guidance_test::Fixture fixture(scale, false, false);
    fixture.document.avoidanceIntents.mode = AvoidanceIntentMode::reactiveOnly;
    fixture.document.arrivalPlacement.guidanceRouting =
        NavigationIncrementalSettings{}.fineGraph(false);
    fixture.document.reservationRecovery.goalHoldSeconds = 1;
    constexpr float step = .03125F;
    StationaryCohortGrant requested{16, 4, 100000};
    requested.trackingMargin = .025F;
    requested.forecast.step(step).steps(8192).hold(1);
    const auto certifiedMargin = requested.trackingMargin;
    bool mutated{};
    fixture.ground->onStamp = [&] {
        if (mutated)
            return;
        mutated = true;
        if (mutation != 1)
            requested.trackingMargin = 0;
        if (mutation != 0)
            requested.forecast.step(step * 2);
    };
    QueryControl control;
    control.memoryBudget = std::make_shared<RetainedMemoryBudget>(1U << 22);
    constexpr std::array modes{MovementPredictionMode::tracking,
                               MovementPredictionMode::brakingPrefix};
    auto transaction = prepareStationaryActorCohort(
        fixture.document, fixture.actors, 0, requested, modes, control);
    require(mutated && transaction.info().status == MovementPreparationStatus::success,
            "native preparation freezes its grant before source callbacks");
    auto published = transaction.publish(fixture.document, fixture.actors, 0);
    require(bool(published), "frozen native grant publishes coherently");
    const auto& binding = *fixture.actors[fixture.mover].reservation;
    const auto sample = published.table->sample(binding.revision, binding.identity, 0);
    require(sample.status == ReservationStatus::success
                && sample.radius == binding.radius + certifiedMargin,
            "published occupation preserves the native certified margin");
    const auto frame = published.execution->advance(fixture.actors, 0);
    require(frame.status == MovementContinuationStatus::success
                && frame.nextSeconds == static_cast<double>(step),
            "execution preserves the native certified timestep");
}
inline void frozenGrant() {
    for (const float scale : {.5F, 1.F, 2.F})
        for (unsigned mutation = 0; mutation < 3; ++mutation)
            frozenGrantCase(scale, mutation);
    std::cout << "cohort_frozen_grant_variants=9\n";
}
} // namespace cohort_publication_test
