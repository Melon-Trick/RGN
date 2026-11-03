#pragma once

#include <rgn/motion/constraints/movement_state_identity.h>
#include <rgn/motion/control/movement_prediction_mode.h>
#include <rgn/motion/control/stationary_cohort_preparation.h>
#include <rgn/planning/core/query_options.h>

#include <array>
#include <atomic>
#include <memory>
#include <stdexcept>

#include <rgn_editor/actors/runtime/motion_publication.h>
#include <rgn_editor/coordination/cohorts/braking_cohort.h>
#include <rgn_editor/coordination/cohorts/cohort_publication.h>

#include "stationary_guidance_fixture.h"

namespace rested_handoff_test {
inline void contracts() {
    using namespace rgn;
    using namespace rgn_editor;
    using editor_tests::require;
    constexpr float step = .03125F;
    const std::array modes{MovementPredictionMode::tracking, MovementPredictionMode::brakingPrefix};
    for (unsigned kind = 0; kind < 7; ++kind) {
        stationary_guidance_test::Fixture f;
        f.document.arrivalPlacement.guidanceRouting =
            NavigationIncrementalSettings{}.fineGraph(false);
        f.document.reservationRecovery.goalHoldSeconds = 1;
        auto& actor = f.actors[f.mover];
        actor.velocity = {.5F, 0, 0};
        actor.acceleration = {.25F, 0, 0};
        auto budget = std::make_shared<RetainedMemoryBudget>(1U << 22);
        auto cancel = std::make_shared<std::atomic_bool>(false);
        QueryControl control;
        control.memoryBudget = budget;
        control.cancellationFlag = cancel;
        auto braking = prepareInitialBrakingActorCohort(f.document, f.actors, 0, step, control);
        auto active = braking.publish(f.document, f.actors, 0);
        require(static_cast<bool>(active), "handoff fixture initial publication");
        require(active.execution->restedHandoff(f.actors, 0).status
                    != MovementContinuationStatus::ready,
                "moving authority cannot transfer");
        LocalAvoidanceSystem solver;
        std::array<ActorMotionPublication, 2> staging;
        for (auto& a : f.actors)
            a.avoidanceId = *solver.addAgent(a.position + a.avoidanceOffset);
        double seconds{};
        while (actor.velocity != Vec3{} || actor.acceleration != Vec3{}) {
            const auto frame = active.execution->advance(f.actors, seconds);
            require(frame.status == MovementContinuationStatus::success, "native stopping frame");
            require(active.execution->restedHandoff(f.actors, seconds).status
                        != MovementContinuationStatus::ready,
                    "authorized but unapplied frame cannot transfer");
            require(publishActorMotionFrame(f.actors, staging, solver, solver, step, 4096).status
                        == ActorPublicationStatus::success,
                    "handoff fixture real observation");
            active.execution->applied(f.actors);
            seconds = frame.nextSeconds;
        }
        auto view = active.execution->restedHandoff(f.actors, seconds);
        require(view.status == MovementContinuationStatus::ready
                    && view.control->memoryBudget == budget
                    && view.spent.physicalSteps == braking.info().physicalSteps,
                "rested view borrows original control and physical work");
        const auto before = actor.physicalMovementObservation();
        actor.position.x += .25F;
        require(active.execution->restedHandoff(f.actors, seconds).status
                    != MovementContinuationStatus::ready,
                "zero velocity alone cannot forge native expected full state");
        actor.position = before.position;
        require(active.execution->restedHandoff(f.actors, seconds).status
                    == MovementContinuationStatus::ready,
                "read-only inspection changes no native expectation");
        StationaryCohortGrant grant{16, 4, 100000};
        grant.forecast.start(seconds).step(step).steps(8192).hold(1);
        grant.trackingMargin = f.document.reservationRecovery.trackingMargin;
        if (kind == 3)
            f.ground->callback = [] { throw std::runtime_error("foreign preparation failure"); };
        if (kind == 4) {
            auto copy = *view.control;
            const auto refused = prepareStationaryActorCohort(
                f.document, f.actors, seconds, grant, modes, copy, active.execution);
            require(refused.info().status == MovementPreparationStatus::unsupportedPlan,
                    "a fresh/copied control is not the inherited grant");
            require(active.execution->restedHandoff(f.actors, seconds).spent == view.spent,
                    "wrong control spends no native work");
            continue;
        }
        if (kind == 5)
            grant.maximumCertificateChecks = 1;
        PreparedStationaryActorCohort candidate;
        bool propagated{};
        try {
            candidate = prepareStationaryActorCohort(
                f.document, f.actors, seconds, grant, modes, *view.control, active.execution);

        } catch (const std::runtime_error&) {
            propagated = true;
            require(kind == 3, "only the deliberate foreign exception is accepted");
            const auto spent = active.execution->restedHandoff(f.actors, seconds).spent;
            require(spent
                        == CohortPreparationWork{grant.forecast.maximumSteps,
                                                 grant.maximumOrders,
                                                 grant.maximumCertificateChecks},
                    "unaccounted exception exhausts remaining allowances without refund");
            continue;
        }
        require(!propagated && kind != 3, "foreign preparation exception must propagate");
        const auto charged = candidate.info().consumedWork;
        require(charged && active.execution->restedHandoff(f.actors, seconds).spent == *charged,
                "the shared preparer accounts before returning, even without publication");
        if (kind == 5) {
            require(candidate.info().status == MovementPreparationStatus::budgetExceeded
                        && charged->certificateChecks == 1,
                    "refused native attempt is debited");
            auto again = prepareStationaryActorCohort(
                f.document, f.actors, seconds, grant, modes, *view.control, active.execution);
            require(again.info().status == MovementPreparationStatus::budgetExceeded
                        && again.info().consumedWork == charged,
                    "same exhausted grant cannot retry free");
            continue;
        }
        require(candidate.info().status == MovementPreparationStatus::success,
                "private handoff routes prepared");
        if (kind == 0)
            f.ground->onStamp = [&] { active.execution->revoke(); };
        if (kind == 1)
            f.ground->onStamp = [&] { f.document.actors[f.fixed].profile.radius *= 2; };
        if (kind == 2)
            *cancel = true;
        if (kind == 6)
            f.ground->onStamp = [&] { static_cast<void>(active.table->advance(2, seconds)); };
        const auto oldBinding = actor.reservation->table;
        const auto published = candidate.publish(f.document, f.actors, seconds);
        require(
            !published && actor.reservation->table == oldBinding
                && motion_detail::identicalMovementState(before,
                                                         actor.physicalMovementObservation()),
            "late parent revoke, document mutation or shared cancellation cannot publish a prefix");
        f.ground->onStamp = {};
    }
}
} // namespace rested_handoff_test
