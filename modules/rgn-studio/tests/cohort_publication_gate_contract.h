#pragma once

#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/motion/avoidance/local_avoidance.h>
#include <rgn/motion/constraints/movement_state_identity.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/movement_prediction_mode.h>
#include <rgn/motion/control/movement_preparation.h>
#include <rgn/motion/control/reserved_movement_continuation.h>
#include <rgn/motion/control/stationary_cohort_preparation.h>
#include <rgn/motion/trajectory/motion_plan.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/coordination/navigation_arrival_layout.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/core/query_options.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <memory>
#include <new>
#include <numbers>
#include <span>
#include <utility>
#include <vector>

#include <rgn_editor/actors/body.h>
#include <rgn_editor/actors/runtime/actor_state.h>
#include <rgn_editor/actors/runtime/motion_publication.h>
#include <rgn_editor/avoidance_intents.h>
#include <rgn_editor/coordination/cohorts/cohort_publication.h>
#include <rgn_editor/coordination/cohorts/cohort_publication_types.h>
#include <rgn_editor/coordination/reservations/actor_continuation.h>

#include "assertions.h"
#include "stationary_guidance_fixture.h"
#include "swept_sphere_contract.h"

namespace cohort_gate_test {
using namespace rgn;
using namespace rgn_editor;
using editor_tests::require;
constexpr std::size_t members = 6;
constexpr float interval = .03125F;

// Foreign read adapter: a ready receipt is observed before the asynchronous
// cancellation command becomes visible. It changes no actor/table/authority.
class Parent final : public IReservedActorContinuation {
public:
    RestedActorContinuation view;
    std::shared_ptr<std::atomic_bool> cancel;
    bool armed{};
    mutable std::size_t reads{};
    std::size_t debits{}, revocations{};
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
    void revoke() noexcept override {
        ++revocations;
    }
    RestedActorContinuation restedHandoff(std::span<const ActorState>,
                                          double) const noexcept override {
        const auto ready = view;
        ++reads;
        if (armed && cancel)
            cancel->store(true);
        return ready;
    }
    bool debitHandoff(CohortPreparationWork work) noexcept override {
        ++debits;
        view.spent.physicalSteps += work.physicalSteps;
        view.spent.orders += work.orders;
        view.spent.certificateChecks += work.certificateChecks;
        return true;
    }
};

inline void configure(stationary_guidance_test::Fixture& f, float scale, bool reverse) {
    auto definition = f.document.actors.front();
    definition.profile.maximumSpeed = 2 * scale;
    definition.profile.maximumAcceleration = definition.profile.maximumDeceleration = 4 * scale;
    definition.profile.maximumJerk = 20 * scale;
    auto provider = f.actors.front().groundProvider;
    f.document.actors.assign(members, definition);
    f.actors.clear();
    f.actors.resize(members);
    f.document.avoidanceIntents.mode = AvoidanceIntentMode::reactiveOnly;
    f.document.arrivalPlacement.guidanceRouting = NavigationIncrementalSettings{}.fineGraph(false);
    f.document.reservationRecovery.goalHoldSeconds = 1;
    for (std::size_t i = 0; i < members; ++i) {
        const auto angle = float(i) * std::numbers::pi_v<float> / 3
                           + (reverse ? std::numbers::pi_v<float> / 2 : 0);
        const auto point = [scale](float phase) {
            return Vec3{2 + 6 * scale * std::cos(phase), -1 + 6 * scale * std::sin(phase), 0};
        };
        auto& actor = f.actors[i];
        actor.position = point(angle);
        actor.targets = {point(angle + 17 * std::numbers::pi_v<float> / 18)};
        actor.arrivalSubset = NavigationArrivalSubset{actor.targets.front(), .1F * scale};
        actor.avoidanceOffset = {0, 0, .2F * scale};
        actor.groundProvider = provider;
        actor.runnable = true;
        actor.controller = MovementController(definition.profile, definition.controller);
        Path path;
        path.points = {{actor.position}, {actor.targets.front()}};
        require(actor.controller.setMotionPlan(MotionPlan::buildConstrained(
                    std::move(path), f.ground, 0, definition.controller.motionPlan)),
                "dense source uses ordinary constrained native controllers");
    }
    if (reverse) {
        std::ranges::reverse(f.actors);
        std::ranges::reverse(f.document.actors);
    }
}

inline std::size_t execute(PublishedActorCohort& published,
                           std::vector<ActorState>& actors,
                           std::ostream& trace,
                           std::size_t caseIndex,
                           float radius) {
    LocalAvoidanceSystem solver;
    std::vector<ActorMotionPublication> staging(actors.size());
    std::vector<Vec3> before(actors.size()), after(actors.size());
    for (auto& actor : actors)
        actor.avoidanceId = *solver.addAgent(actor.position + actor.avoidanceOffset);
    double seconds{};
    std::size_t arrived{}, frames{};
    while (frames < 4096 && arrived < actors.size()) {
        for (std::size_t i = 0; i < actors.size(); ++i)
            before[i] = actors[i].position + actors[i].avoidanceOffset;
        const auto step = published.execution->advance(actors, seconds);
        require(step.status == MovementContinuationStatus::success,
                "sole native dense authority stages one complete frame");
        require(publishActorMotionFrame(actors, staging, solver, solver, interval, 4096).status
                    == ActorPublicationStatus::success,
                "host applies the complete exact-kinematic frame once");
        published.execution->applied(actors);
        seconds = step.nextSeconds;
        ++frames;
        arrived = 0;
        for (std::size_t i = 0; i < actors.size(); ++i) {
            auto& actor = actors[i];
            after[i] = actor.position + actor.avoidanceOffset;
            if (actor.movement.reachedPathEnd) {
                require(actor.velocity == Vec3{} && actor.acceleration == Vec3{},
                        "arrival flags follow observed exact rest");
                actor.arrived = actor.parked = true;
            }
            arrived += actor.arrived ? 1U : 0U;
            trace << caseIndex << ',' << frames << ',' << seconds << ',' << i << ',' << after[i].x
                  << ',' << after[i].y << ',' << after[i].z << ',' << radius << '\n';
        }
        require(motion_test::separatedSweeps(before, after, 2 * double(radius)),
                "independent swept-sphere oracle checks every dense physical frame");
    }
    require(arrived == actors.size(), "all dense routes complete under the original fixture grant");
    return frames;
}

inline void
runCase(float scale, bool reverse, unsigned category, std::size_t index, std::ostream& trace) {
    auto budget = std::make_shared<RetainedMemoryBudget>(1U << 22);
    std::size_t frames{};
    {
        stationary_guidance_test::Fixture f(scale, false, false);
        configure(f, scale, reverse);
        auto root = std::make_shared<std::atomic_bool>(false);
        auto child = std::make_shared<std::atomic_bool>(false);
        QueryControl control;
        control.memoryBudget = budget;
        control.cancellationFlag = root;
        f.document.actors.back().query.execution.cancellationFlag = child;
        auto parent = std::make_shared<Parent>();
        parent->view = {MovementContinuationStatus::ready, &control, {}};
        StationaryCohortGrant grant{16, 4, 100000};
        grant.forecast.step(interval).steps(8192).hold(1);
        grant.trackingMargin = .025F * scale;
        constexpr std::array modes{MovementPredictionMode::tracking,
                                   MovementPredictionMode::brakingPrefix};
        auto transaction =
            prepareStationaryActorCohort(f.document, f.actors, 0, grant, modes, control, parent);
        if (transaction.info().status != MovementPreparationStatus::success)
            std::cerr << "dense preparation status=" << int(transaction.info().status)
                      << " physical=" << transaction.info().preparation.physicalSteps << '\n';
        require(transaction.info().status == MovementPreparationStatus::success
                    && parent->debits == 1 && transaction.info().consumedWork == parent->view.spent,
                "all dense candidates prepare under one inherited cumulative grant");
        const auto charged = parent->view.spent;
        std::vector<MovementState> observations;
        // M fixture members: one reserve, O(M) time/storage for the read-set;
        // allocator/reclamation costs remain separate. No production speedup claim.
        observations.reserve(f.actors.size());
        for (const auto& actor : f.actors)
            observations.push_back(actor.physicalMovementObservation());
        if (category == 1 || category == 2) {
            parent->cancel = category == 1 ? root : child;
            parent->armed = true;
        } else if (category == 3)
            f.ground->onStamp = [&] { ++f.actors.back().routeRevision; };
        else if (category == 4)
            f.ground->onStamp = [] { throw std::bad_alloc{}; };
        bool threw{};
        PublishedActorCohort published;
        try {
            published = transaction.publish(f.document, f.actors, 0);
        } catch (const std::bad_alloc&) {
            threw = true;
        }
        const auto expected = category == 3 ? MovementPreparationStatus::staleSource
                                            : MovementPreparationStatus::cancelled;
        require(
            category == 0   ? bool(published)
            : category == 4 ? threw && !published
                            : !published && transaction.info().status == expected,
            "late parent cancellation and crossed observations refuse before cohort publication");
        require(parent->debits == 1 && parent->view.spent == charged && parent->revocations == 0,
                "publication never refunds work or revokes the previous authority");
        for (std::size_t i = 0; i < f.actors.size(); ++i) {
            require(motion_detail::identicalMovementState(
                        observations[i], f.actors[i].physicalMovementObservation()),
                    "no observation changes during collective admission");
            if (category != 0)
                require(!f.actors[i].reservation, "refusal publishes no member prefix");
        }
        if (published)
            frames = execute(published,
                             f.actors,
                             trace,
                             index,
                             bodyEnclosingRadius(f.document.actors[0].body,
                                                 f.document.actors[0].profile.radius,
                                                 f.document.actors[0].profile.height,
                                                 f.document.actors[0].profile.radius));
    }
    require(budget->used() == 0, "all dense candidate/execution leases are released");
    std::cout << "cohort_gate_case scale=" << scale << " reverse=" << reverse
              << " category=" << category << " members=" << members << " frames=" << frames
              << " arrivals=" << (category == 0 ? members : 0) << '\n';
}
inline void run(const std::filesystem::path& output) {
    std::cout << "cohort_gate_contract_begin\n";
    std::ofstream trace(output / "dense-gate.csv");
    require(bool(trace), "explicit bounded native dense trace opens");
    trace << "case,frame,seconds,actor,x,y,z,radius\n" << std::setprecision(17);
    std::size_t cases{};
    for (float scale : {.5F, 1.F, 2.F})
        for (bool reverse : {false, true})
            for (unsigned category : {1U, 0U, 2U, 3U, 4U})
                runCase(scale, reverse, category, cases++, trace);
    require(bool(trace), "native dense trace completed without output failure");
    std::cout << "cohort_gate_contract cases=" << cases
              << " categories=5 arrivals=36 refusals=24\n";
}
} // namespace cohort_gate_test
