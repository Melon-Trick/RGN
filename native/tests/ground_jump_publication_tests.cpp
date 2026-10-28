#include <rgn/engine/navigation_engine_types.h>
#include <rgn/motion/actions/navigation_action_system.h>
#include <rgn/motion/models/navigation_support_state.h>
#include <rgn/navigation/ground/ground_navigation_provider.h>
#include <rgn/planning/core/navigation_pathing_types.h>

#include <array>
#include <cstddef>
#include <cstdlib>
#include <exception>
#include <iostream>
#include <stdexcept>
#include <string_view>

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

void publishProvider(Journey& journey, bool accepted, const GroundBuildSettings& settings) {
    const auto revision = journey.provider->revision();
    const auto result =
        journey.provider->build(journey.scene.geometry(),
                                {journey.scene.point(-5, -3, -1), journey.scene.point(5, 3, 3)},
                                settings);
    require(static_cast<bool>(result) == accepted
                && (accepted ? journey.provider->revision() > revision
                             : journey.provider->revision() == revision),
            "only successful publication advances the source identity");
}

void republish(Journey& journey, bool accepted) {
    const auto before = journey.engine.pendingAction(*journey.agent);
    require(before.has_value(), "publication test requires a host-owned running action");
    auto settings = journey.scene.build();
    if (!accepted)
        settings.cellSize = 0;
    if (journey.region) {
        const auto result = journey.engine.replaceGround(
            *journey.region,
            journey.scene.geometry(),
            {journey.scene.point(-5, -3, -1), journey.scene.point(5, 3, 3)},
            settings);
        require(static_cast<bool>(result) == accepted
                    && (!accepted || result.region == *journey.region),
                "Engine replacement preserves its logical region handle");
    } else
        publishProvider(journey, accepted, settings);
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
        const auto status = journey.engine.status(*journey.agent);
        require(status.state == frame.state && status.pathStatus == frame.pathStatus
                    && status.request == frame.request && !status.movement.valid,
                "world invalidation cannot mask a physical refusal in status");
        const auto next = journey.engine.update(*journey.agent, journey.state, tick);
        require(next.state == frame.state && next.pathStatus == frame.pathStatus
                    && next.request == frame.request && !next.movement.valid,
                "world invalidation cannot authorize an implicit retry after physical refusal");
        return;
    }
    // Engine retains the ongoing goal intent and exposes its existing pending-replan
    // state. This tick must not publish movement or a new request. A later observed
    // update may replan under that facade contract; this test does not execute it.
    require(frame.state == NavigationEngineAgentState::awaitingPath
                && frame.pathStatus == PathStatus::staleVolume,
            "old destination support cannot authorize motion on a newer publication");
}

void exercise(Change change,
              const Scene& scene,
              NavigationSupportState freshSupport,
              WorldOwner owner) {
    Journey journey{scene, owner};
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
    require(retained && retained->contains(pending.landing),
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
void run(Change change, const Scene& scene, NavigationSupportState support, WorldOwner owner) {
    try {
        exercise(change, scene, support, owner);
    } catch (...) {
        std::cerr << "change=" << static_cast<int>(change) << " scale=" << scene.scale
                  << " offset=" << scene.offset << " rotated=" << scene.rotated
                  << " reverse=" << scene.reverse << " support=" << static_cast<int>(support)
                  << '\n';
        throw;
    }
}
template <class Test>
void forScenes(Test test) {
    for (float scale : {.5F, 1.F, 2.F})
        for (float offset : {-32.F, 32.F})
            for (bool rotated : {false, true})
                for (bool reverse : {false, true})
                    test(Scene{scale, offset, rotated, reverse});
}

void publicationMatrix(WorldOwner owner) {
    std::array<std::size_t, 5> counts{};
    for (const auto change : {Change::rejected,
                              Change::midFlight,
                              Change::afterAcknowledgement,
                              Change::wrongFloor,
                              Change::lostSupport})
        forScenes([&](const Scene& scene) {
            run(change, scene, NavigationSupportState::unknown, owner);
            ++counts[static_cast<std::size_t>(change)];
            if (change == Change::lostSupport) {
                run(change, scene, NavigationSupportState::unsupported, owner);
                ++counts[static_cast<std::size_t>(change)];
            }
        });
    std::cout << "publication_rejected_arrivals=" << counts[0]
              << " changed_mid_flight=" << counts[1] << " changed_after_ack=" << counts[2]
              << " wrong_floor=" << counts[3] << " fresh_support_refused=" << counts[4] << '\n';
}

enum class Terminal {
    unknownSupport,
    unsupportedSupport,
    wrongFloor,
    cancelled,
    failed
};

void checkTerminal(const NavigationPendingAction& pending,
                   Terminal outcome,
                   const NavigationEngineFrame& frame) {
    const auto expectedState = outcome == Terminal::cancelled
                                   ? NavigationEngineAgentState::cancelled
                                   : NavigationEngineAgentState::failed;
    // Engine.cancel retires execution, retaining the last successful query result.
    // Model-authorized physical interruption has its separate cancelled path result.
    const auto expectedPath =
        outcome == Terminal::cancelled ? PathStatus::success : PathStatus::noPath;
    require(frame.state == expectedState && frame.pathStatus == expectedPath
                && frame.request == pending.execution.request && !frame.movement.valid,
            "terminal execution must preserve its typed refusal and request without actuation");
}

void checkTerminalObservation(Journey& journey,
                              const NavigationPendingAction& pending,
                              Terminal outcome) {
    checkTerminal(pending, outcome, journey.engine.status(*journey.agent));
    const auto observed = journey.state;
    const auto statistics = journey.engine.runtimeStats();
    checkTerminal(pending, outcome, journey.engine.update(*journey.agent, journey.state, tick));
    require(journey.engine.runtimeStats().automaticRepaths == statistics.automaticRepaths
                && journey.engine.runtimeStats().submittedJobs == statistics.submittedJobs
                && journey.state.position == observed.position
                && journey.state.velocity == observed.velocity
                && journey.state.acceleration == observed.acceleration,
            "a terminal observation neither schedules work nor changes host physical state");
}

void terminalNotifications(const Scene& scene,
                           WorldOwner owner,
                           Terminal outcome,
                           bool notifyBefore) {
    Journey journey{scene, owner};
    const auto pending = journey.approach();
    journey.inspectPending(pending);
    const bool inFlight = outcome == Terminal::cancelled || outcome == Terminal::failed;
    journey.flyUntil(pending, inFlight ? 16 : 32, [&](std::size_t frame) {
        if (notifyBefore && frame == 8) {
            republish(journey, true);
            journey.engine.notifyNavigationChanged({scene.point(-5, -3, -1), scene.point(5, 3, 3)});
        }
    });
    if (inFlight)
        require(journey.state.velocity != Vec3{},
                "cancellation/failure must retain physical momentum");
    else {
        journey.observeImpact(pending,
                              outcome == Terminal::wrongFloor       ? Outcome::wrongLanding
                              : outcome == Terminal::unknownSupport ? Outcome::unknownLanding
                                                                    : Outcome::unsupportedLanding);
    }
    require(!journey.engine.completeAction(*journey.agent,
                                           pending.execution.id,
                                           pending.execution.request,
                                           NavigationActionStatus::interrupted),
            "host acknowledgement cannot impersonate a model-authorized physical interruption");
    if (outcome == Terminal::cancelled)
        require(journey.engine.cancel(*journey.agent),
                "host cancels navigation without a fabricated stop");
    else {
        const auto actionOutcome = outcome == Terminal::failed ? NavigationActionStatus::failed
                                                               : NavigationActionStatus::succeeded;
        require(journey.engine.completeAction(
                    *journey.agent, pending.execution.id, pending.execution.request, actionOutcome),
                "host terminal acknowledgement");
    }
    checkTerminal(pending, outcome, journey.consumeSuccess());
    require(!journey.engine.pendingAction(*journey.agent)
                && !journey.engine.completeAction(*journey.agent,
                                                  pending.execution.id,
                                                  pending.execution.request,
                                                  NavigationActionStatus::succeeded),
            "terminal completion consumes one action and cannot be acknowledged twice");
    checkTerminalObservation(journey, pending, outcome);
    journey.engine.notifyNavigationChanged({scene.point(-5, -3, -1), scene.point(5, 3, 3)});
    checkTerminalObservation(journey, pending, outcome);
    // A new explicit request is permitted, not promised feasible from an airborne pose.
    // Its identity must change even if Ground refuses that new query; no snap is applied.
    const auto next = journey.engine.navigate(*journey.agent, journey.state.position, journey.goal);
    require(next.request != 0 && next.request != pending.execution.request,
            "terminal execution cannot prevent a new explicitly requested attempt");
}

bool runTerminal(
    const Scene& scene, WorldOwner owner, Terminal outcome, bool before, bool& reported) {
    try {
        terminalNotifications(scene, owner, outcome, before);
        return true;
    } catch (const std::exception& error) {
        if (!reported)
            std::cerr << "terminal=" << static_cast<int>(outcome) << " before=" << before
                      << " scale=" << scene.scale << " offset=" << scene.offset
                      << " rotated=" << scene.rotated << " reverse=" << scene.reverse
                      << " error=" << error.what() << '\n';
        reported = true;
        return false;
    }
}

bool terminalMatrix(WorldOwner owner) {
    std::array<std::size_t, 5> passed{}, total{};
    std::array<bool, 5> reported{};
    for (const auto outcome : {Terminal::unknownSupport,
                               Terminal::unsupportedSupport,
                               Terminal::wrongFloor,
                               Terminal::cancelled,
                               Terminal::failed}) {
        const auto index = static_cast<std::size_t>(outcome);
        forScenes([&](const Scene& scene) {
            for (bool before : {false, true}) {
                ++total[index];
                if (runTerminal(scene, owner, outcome, before, reported[index]))
                    ++passed[index];
            }
        });
    }
    std::cout << "terminal_unknown=" << passed[0] << '/' << total[0] << " unsupported=" << passed[1]
              << '/' << total[1] << " wrong_floor=" << passed[2] << '/' << total[2]
              << " cancelled=" << passed[3] << '/' << total[3] << " failed=" << passed[4] << '/'
              << total[4] << '\n';
    return passed == total;
}
} // namespace

int main(int argc, char** argv) {
    try {
        auto owner = WorldOwner::borrowedProvider;
        bool terminal = false;
        for (int i = 1; i < argc; ++i) {
            const std::string_view flag{argv[i]};
            if (flag == "--engine-owned")
                owner = WorldOwner::engineRegion;
            else if (flag == "--terminal-notifications")
                terminal = true;
            else
                throw std::runtime_error("unknown publication fixture flag");
        }
        if (terminal)
            return terminalMatrix(owner) ? EXIT_SUCCESS : EXIT_FAILURE;
        publicationMatrix(owner);
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return EXIT_FAILURE;
    }
}
