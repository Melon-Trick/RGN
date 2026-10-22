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
// Adversarial replacement owner exercises the existing polymorphic handoff
// boundary. It supplies no navigation algorithm and cannot move or publish bodies.
class HandoffProbe final : public IReservedActorContinuation {
public:
    RestedActorContinuation view;
    StationaryCohortGrant* mutate{};
    bool accepts{true};
    mutable std::size_t captures{};
    std::size_t debits{};
    CohortPreparationWork charged;
    ActorContinuationAudit audit() const noexcept override {
        return {};
    }
    MovementContinuationInfo advance(std::span<ActorState>, double) override {
        return {};
    }
    std::span<const std::size_t> actorIndices() const noexcept override {
        return {};
    }
    std::span<const ReservedMovementStep> frames() const noexcept override {
        return {};
    }
    void applied(std::span<ActorState>) noexcept override {}
    void revoke() noexcept override {}
    RestedActorContinuation restedHandoff(std::span<const ActorState>,
                                          double) const noexcept override {
        ++captures;
        if (mutate) {
            mutate->trackingMargin = 0;
            mutate->maximumOrders = 0;
        }
        return view;
    }
    bool debitHandoff(CohortPreparationWork work) noexcept override {
        ++debits;
        charged = work;
        return accepts;
    }
};
inline void inheritedGrant() {
    for (unsigned kind = 0; kind < 8; ++kind) {
        stationary_guidance_test::Fixture fixture;
        QueryControl control;
        control.memoryBudget = std::make_shared<RetainedMemoryBudget>(1U << 22);
        const auto copy = control;
        StationaryCohortGrant requested{16, 4, 100000};
        requested.forecast.step(.03125F).steps(8192).hold(1);
        requested.trackingMargin = .025F;
        const auto frozen = requested;
        auto parent = std::make_shared<HandoffProbe>();
        parent->view = {MovementContinuationStatus::ready, &control, {1, 1, 1}};
        if (kind == 0)
            parent->view.status = MovementContinuationStatus::unsupportedCapability;
        if (kind == 1)
            parent->view.control = &copy;
        if (kind == 2)
            parent->view.spent.physicalSteps = requested.forecast.maximumSteps;
        if (kind == 3)
            parent->view.spent.orders = requested.maximumOrders;
        if (kind == 4)
            parent->view.spent.certificateChecks = requested.maximumCertificateChecks;
        parent->accepts = kind != 5;
        if (kind == 7)
            parent->mutate = &requested;
        // Empty permitted modes refuse before native work. Even that refusal must
        // account once when a parent was accepted, and never debit a rejected parent.
        const auto candidate = prepareStationaryActorCohort(
            fixture.document, fixture.actors, 0, requested, {}, control, parent);
        const auto& info = candidate.info();
        require(parent->captures == 1 && info.requestedGrant
                    && info.requestedGrant->maximumOrders == frozen.maximumOrders
                    && info.requestedGrant->trackingMargin == frozen.trackingMargin,
                "requested grant freezes before every parent callback");
        const auto expected = kind >= 2 && kind <= 5 ? MovementPreparationStatus::budgetExceeded
                                                     : MovementPreparationStatus::unsupportedPlan;
        require(info.status == expected && parent->debits == (kind >= 5 ? 1U : 0U),
                "rejected handoff and exhausted quota scopes never start a new attempt");
        if (kind >= 5)
            require(parent->charged == CohortPreparationWork{}
                        && info.consumedWork == info.inheritedWork,
                    "zero native work does not renew or refund inherited work");
        require(!info.published && !fixture.actors[fixture.mover].reservation,
                "a refused handoff publishes no host binding");
    }
    std::cout << "cohort_inherited_grant_variants=8\n";
}
inline void frozenGrant() {
    inheritedGrant();
    for (const float scale : {.5F, 1.F, 2.F})
        for (unsigned mutation = 0; mutation < 3; ++mutation)
            frozenGrantCase(scale, mutation);
    std::cout << "cohort_frozen_grant_variants=9\n";
}
} // namespace cohort_publication_test
