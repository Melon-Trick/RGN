package fr.vriege.rgn;

import static fr.vriege.rgn.JavaGroundJumpFixture.TICK;
import static fr.vriege.rgn.JavaGroundJumpFixture.check;
import static fr.vriege.rgn.JavaGroundJumpFixture.finish;
import static fr.vriege.rgn.JavaGroundJumpFixture.flyUntil;
import static fr.vriege.rgn.JavaGroundJumpFixture.rejected;
import static fr.vriege.rgn.JavaGroundJumpFixture.resting;

import fr.vriege.rgn.JavaGroundJumpFixture.Journey;
import fr.vriege.rgn.JavaGroundJumpFixture.Scene;
import fr.vriege.rgn.navigation.engine.NavigationEngineAgentState;
import fr.vriege.rgn.navigation.engine.NavigationEngineFrame;
import fr.vriege.rgn.navigation.engine.actions.NavigationActionOutcome;
import fr.vriege.rgn.navigation.engine.actions.PendingNavigationAction;
import fr.vriege.rgn.navigation.movement.MovementSupport;
import fr.vriege.rgn.runtime.NativeException;
import fr.vriege.rgn.runtime.NativeStatus;
import java.util.function.Consumer;

/** Composes the existing owned Ground publication and terminal contracts through FFM only. */
final class JavaGroundActionPublicationTest {
    private JavaGroundActionPublicationTest() {}

    private enum Change {
        REJECTED,
        MID_FLIGHT,
        AFTER_ACK,
        WRONG_FLOOR,
        LOST_SUPPORT
    }

    private enum Terminal {
        UNKNOWN_SUPPORT,
        UNSUPPORTED_SUPPORT,
        WRONG_FLOOR,
        CANCELLED,
        FAILED
    }

    private static void republish(Journey j, boolean accepted) {
        var before = j.agent.pendingAction().orElseThrow();
        try {
            var region = j.engine.geometry().replaceGround(j.region, j.scene.geometry(), j.scene.bounds(), c -> {
                j.scene.configure(c);
                if (!accepted) c.maximumTriangles(1);
            });
            check(accepted, "Java rejected build must reach native quota refusal");
            check(
                    region.index() == j.region.index() && region.generation() == j.region.generation(),
                    "Java replacement preserves region identity");
        } catch (NativeException refusal) {
            check(
                    !accepted && refusal.status() == NativeStatus.BUDGET_EXCEEDED,
                    "Java typed native publication refusal");
        }
        check(
                j.agent.pendingAction().orElseThrow().equals(before),
                "Java publication cannot renew, retarget or advance action");
    }

    private static void consumed(Journey j, PendingNavigationAction action) {
        check(j.agent.pendingAction().isEmpty(), "Java terminal action retired");
        rejected(() -> j.agent.completeAction(action, NavigationActionOutcome.SUCCEEDED));
    }

    private static void publicationResult(Journey j, PendingNavigationAction action, Change change) {
        var frame = j.agent.update(j.state, TICK);
        check(
                !frame.movement().valid() && frame.requestId() == action.requestId(),
                "Java acknowledgement spends no second movement tick or request");
        consumed(j, action);
        if (change == Change.REJECTED) {
            check(frame.state() == NavigationEngineAgentState.MOVING, "Java refused publication retains old route");
            finish(j.agent, j.state, j.arrival, .1F * j.scene.scale());
        } else if (change == Change.WRONG_FLOOR || change == Change.LOST_SUPPORT) {
            terminalResult(frame, action, Terminal.WRONG_FLOOR);
            terminalResult(j.agent.status(), action, Terminal.WRONG_FLOOR);
            terminalResult(j.agent.update(j.state, TICK), action, Terminal.WRONG_FLOOR);
        } else {
            // Existing C transport folds staleVolume into NO_PATH. Lifecycle remains awaitingPath.
            check(
                    frame.state() == NavigationEngineAgentState.AWAITING_PATH
                            && frame.pathStatus() == NativeStatus.NO_PATH,
                    "Java stale landing awaits replanning without actuation");
        }
    }

    private static void publication(RGN sdk, Scene scene, Change change, MovementSupport support) {
        try (var j = new Journey(sdk, scene)) {
            var action = j.approach();
            // Public ports expose immutable metadata, not the C++ leaf constraint interface.
            try (var old = j.agent.motionPlan()) {
                var before = old.departure(0).orElseThrow();
                j.state = flyUntil(sdk, j.agent, action, j.state, scene, 32, frame -> {
                    if (frame == 16 && change != Change.AFTER_ACK) republish(j, change != Change.REJECTED);
                });
                check(old.departure(0).orElseThrow().equals(before), "Java old plan metadata survives replacement");
                j.state = resting(
                        change == Change.WRONG_FLOOR ? action.traversal().takeoff() : j.state.position(),
                        change == Change.LOST_SUPPORT ? support : MovementSupport.SUPPORTED);
                j.agent.completeAction(action, NavigationActionOutcome.SUCCEEDED);
                if (change == Change.AFTER_ACK) republish(j, true);
                publicationResult(j, action, change);
                j.agent.close();
                j.engine.close();
                check(old.departure(0).orElseThrow().equals(before), "Java old plan outlives Engine");
            }
        }
    }

    private static void terminalResult(NavigationEngineFrame frame, PendingNavigationAction action, Terminal outcome) {
        check(
                frame.state()
                                == (outcome == Terminal.CANCELLED
                                        ? NavigationEngineAgentState.CANCELLED
                                        : NavigationEngineAgentState.FAILED)
                        && frame.pathStatus()
                                == (outcome == Terminal.CANCELLED ? NativeStatus.SUCCESS : NativeStatus.NO_PATH)
                        && frame.requestId() == action.requestId()
                        && !frame.movement().valid(),
                "Java terminal state preserves cause and request without actuation");
    }

    private static void terminalObservation(Journey j, PendingNavigationAction action, Terminal outcome) {
        var physical = j.state;
        terminalResult(j.agent.status(), action, outcome);
        var before = j.engine.runtimeStats();
        terminalResult(j.agent.update(j.state, TICK), action, outcome);
        var after = j.engine.runtimeStats();
        check(
                before.automaticRepaths() == after.automaticRepaths()
                        && before.submittedJobs() == after.submittedJobs()
                        && j.state.equals(physical),
                "Java terminal tick neither schedules work nor modifies host physical state");
    }

    private static void terminal(RGN sdk, Scene scene, Terminal outcome, boolean before) {
        try (var j = new Journey(sdk, scene)) {
            var action = j.approach();
            boolean inFlight = outcome == Terminal.CANCELLED || outcome == Terminal.FAILED;
            j.state = flyUntil(sdk, j.agent, action, j.state, scene, inFlight ? 16 : 32, frame -> {
                if (before && frame == 8) {
                    republish(j, true);
                    j.engine.notifyChanged(scene.bounds());
                }
            });
            if (!inFlight) {
                var support = outcome == Terminal.UNKNOWN_SUPPORT
                        ? MovementSupport.UNKNOWN
                        : outcome == Terminal.UNSUPPORTED_SUPPORT
                                ? MovementSupport.UNSUPPORTED
                                : MovementSupport.SUPPORTED;
                j.state = resting(
                        outcome == Terminal.WRONG_FLOOR ? action.traversal().takeoff() : j.state.position(), support);
            }
            if (outcome == Terminal.CANCELLED) j.agent.cancel();
            else
                j.agent.completeAction(
                        action,
                        outcome == Terminal.FAILED
                                ? NavigationActionOutcome.FAILED
                                : NavigationActionOutcome.SUCCEEDED);
            terminalResult(j.agent.update(j.state, TICK), action, outcome);
            consumed(j, action);
            terminalObservation(j, action, outcome);
            j.engine.notifyChanged(scene.bounds());
            terminalObservation(j, action, outcome);
            try {
                j.agent.navigate(j.state.position(), j.goal);
            } catch (NativeException refusal) {
                check(refusal.status() == NativeStatus.NO_PATH, "Java explicit airborne request may be infeasible");
            }
            long next = j.agent.status().requestId();
            check(next != 0 && next != action.requestId(), "Java explicit new attempt has a new identity");
        }
    }

    private static void scenes(Consumer<Scene> operation) {
        for (float scale : new float[] {.5F, 1.F, 2.F})
            for (float offset : new float[] {-32.F, 32.F})
                for (boolean rotated : new boolean[] {false, true})
                    for (boolean reverse : new boolean[] {false, true})
                        operation.accept(new Scene(scale, offset, rotated, reverse));
    }

    static void run() {
        var sdk = RGN.loadDefault();
        for (var change : Change.values())
            scenes(scene -> {
                publication(sdk, scene, change, MovementSupport.UNKNOWN);
                if (change == Change.LOST_SUPPORT) publication(sdk, scene, change, MovementSupport.UNSUPPORTED);
            });
        System.out.println(
                "java_publication_rejected_arrivals=24 mid_flight=24 after_ack=24 wrong_floor=24 lost_support=48");
        for (var outcome : Terminal.values())
            scenes(scene -> {
                terminal(sdk, scene, outcome, false);
                terminal(sdk, scene, outcome, true);
            });
        System.out.println("java_terminal_unknown=48 unsupported=48 wrong_floor=48 cancelled=48 failed=48");
    }

    public static void main(String[] args) {
        JavaGroundJumpJourneyTest.run();
        run();
    }
}
