#include <rgn/engine/navigation_engine_types.h>
#include <rgn/motion/actions/navigation_action_system.h>
#include <rgn/motion/models/navigation_support_state.h>
#include <rgn/planning/core/navigation_pathing_types.h>

#include <array>
#include <cstddef>
#include <cstdlib>
#include <exception>
#include <iostream>

#include <rgn_test/ground_jump/fixture.h>

namespace {
using namespace rgn;
using namespace rgn_test::ground_jump;

enum class Change {
    rejected,
    midFlight,
    afterAcknowledgement,
    wrongFloor,
    lostSupport
};

void republish(Journey& journey, bool accepted) {
    const auto before = journey.engine.pendingAction(*journey.agent);
    require(before.has_value(), "publication test requires a host-owned running action");
    const auto revision = journey.provider->revision();
    auto settings = journey.scene.build();
    if (!accepted)
        settings.cellSize = 0;
    const auto result =
        journey.provider->build(journey.scene.geometry(),
                                {journey.scene.point(-5, -3, -1), journey.scene.point(5, 3, 3)},
                                settings);
    require(static_cast<bool>(result) == accepted
                && (accepted ? journey.provider->revision() > revision
                             : journey.provider->revision() == revision),
            "only successful publication advances the source identity");
    const auto after = journey.engine.pendingAction(*journey.agent);
    require(after && after->execution.id == before->execution.id
                && after->execution.request == before->execution.request
                && after->execution.elapsedSeconds == before->execution.elapsedSeconds
                && after->takeoff == before->takeoff && after->landing == before->landing
                && after->execution.traversal.providerLink->source
                       == before->execution.traversal.providerLink->source
                && after->execution.traversal.providerLink->reference
                       == before->execution.traversal.providerLink->reference,
            "publication cannot renew, retarget or advance a host-owned action");
}

void checkResult(Journey& journey,
                 const NavigationPendingAction& pending,
                 const NavigationEngineFrame& frame,
                 Change change) {
    require(!frame.movement.valid && frame.request == pending.execution.request
                && !journey.engine.pendingAction(*journey.agent)
                && !journey.engine.completeAction(*journey.agent,
                                                  pending.execution.id,
                                                  pending.execution.request,
                                                  NavigationActionStatus::succeeded),
            "acknowledgement spends no second movement tick and consumes exactly one action");
    if (change == Change::rejected) {
        require(frame.state == NavigationEngineAgentState::moving,
                "failed publication leaves the old destination usable");
        journey.finish();
        return;
    }
    if (change == Change::wrongFloor || change == Change::lostSupport) {
        require(frame.state == NavigationEngineAgentState::failed
                    && frame.pathStatus == PathStatus::noPath,
                "physical landing refusal precedes stale-source recovery");
        return;
    }
    // Engine retains the ongoing goal intent and exposes its existing pending-replan
    // state. This tick must not publish movement or a new request. A later observed
    // update may replan under that facade contract; this test does not execute it.
    require(frame.state == NavigationEngineAgentState::awaitingPath
                && frame.pathStatus == PathStatus::staleVolume,
            "old destination support cannot authorize motion on a newer publication");
}

void exercise(Change change, const Scene& scene, NavigationSupportState freshSupport) {
    Journey journey{scene};
    const auto pending = journey.approach();
    journey.inspectPending(pending);
    const auto oldPlan = journey.engine.motionPlan(*journey.agent);
    require(oldPlan.has_value(), "published plan must remain owned");
    const auto landing = oldPlan->segment(1);
    require(landing.has_value(), "published destination leaf must remain owned");
    const auto retained = landing->constraint();
    require(retained && retained->contains(pending.landing), "retained destination before flight");
    journey.flyToLanding(pending, [&](std::size_t frame) {
        if (frame == 16 && change != Change::afterAcknowledgement)
            republish(journey, change != Change::rejected);
    });
    require(retained->contains(pending.landing),
            "the old support remains coherent, independently of publication freshness");
    journey.observeImpact(pending,
                          change == Change::wrongFloor ? Outcome::wrongLanding : Outcome::arrival);
    journey.queueSuccess(pending);
    if (change == Change::afterAcknowledgement)
        republish(journey, true);
    if (change == Change::lostSupport)
        journey.state.support = freshSupport;
    checkResult(journey, pending, journey.consumeSuccess(), change);
}
void run(Change change, const Scene& scene, NavigationSupportState support) {
    try {
        exercise(change, scene, support);
    } catch (...) {
        std::cerr << "change=" << static_cast<int>(change) << " scale=" << scene.scale
                  << " offset=" << scene.offset << " rotated=" << scene.rotated
                  << " reverse=" << scene.reverse << " support=" << static_cast<int>(support)
                  << '\n';
        throw;
    }
}
} // namespace

int main() {
    try {
        std::array<std::size_t, 5> counts{};
        for (const auto change : {Change::rejected,
                                  Change::midFlight,
                                  Change::afterAcknowledgement,
                                  Change::wrongFloor,
                                  Change::lostSupport})
            for (float scale : {.5F, 1.F, 2.F})
                for (float offset : {-32.F, 32.F})
                    for (bool rotated : {false, true})
                        for (bool reverse : {false, true}) {
                            const Scene scene{scale, offset, rotated, reverse};
                            run(change, scene, NavigationSupportState::unknown);
                            ++counts[static_cast<std::size_t>(change)];
                            if (change == Change::lostSupport) {
                                run(change, scene, NavigationSupportState::unsupported);
                                ++counts[static_cast<std::size_t>(change)];
                            }
                        }
        std::cout << "publication_rejected_arrivals=" << counts[0]
                  << " changed_mid_flight=" << counts[1] << " changed_after_ack=" << counts[2]
                  << " wrong_floor=" << counts[3] << " fresh_support_refused=" << counts[4] << '\n';
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return EXIT_FAILURE;
    }
}
