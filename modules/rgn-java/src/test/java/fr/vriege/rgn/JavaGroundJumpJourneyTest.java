package fr.vriege.rgn;

import static fr.vriege.rgn.JavaGroundJumpFixture.TICK;
import static fr.vriege.rgn.JavaGroundJumpFixture.check;
import static fr.vriege.rgn.JavaGroundJumpFixture.finish;
import static fr.vriege.rgn.JavaGroundJumpFixture.fly;
import static fr.vriege.rgn.JavaGroundJumpFixture.integrate;
import static fr.vriege.rgn.JavaGroundJumpFixture.rejected;
import static fr.vriege.rgn.JavaGroundJumpFixture.resting;

import fr.vriege.rgn.JavaGroundJumpFixture.Journey;
import fr.vriege.rgn.JavaGroundJumpFixture.Scene;
import fr.vriege.rgn.geometry.Vec3;
import fr.vriege.rgn.navigation.NavigationDomains;
import fr.vriege.rgn.navigation.engine.NavigationEngineAgent;
import fr.vriege.rgn.navigation.engine.NavigationEngineAgentState;
import fr.vriege.rgn.navigation.engine.actions.NavigationActionOutcome;
import fr.vriege.rgn.navigation.engine.actions.PendingNavigationAction;
import fr.vriege.rgn.navigation.movement.MovementState;
import fr.vriege.rgn.navigation.movement.MovementSupport;

/** Same generated two-platform journey as C++/C, through the public FFM API.
 * Contacts and flight are simulated by this host; Java contains no navigation algorithm. */
final class JavaGroundJumpJourneyTest {
    private JavaGroundJumpJourneyTest() {}

    private static void exercise(RGN sdk, Scene scene, int outcome) {
        try (var journey = new Journey(sdk, scene)) {
            journey.approach();
            executePending(sdk, journey.agent, scene, outcome, journey.state, journey.arrival);
        }
    }

    private static void executePending(
            RGN sdk, NavigationEngineAgent agent, Scene scene, int outcome, MovementState state, Vec3 arrival) {
        var action = agent.pendingAction().orElseThrow();
        var provenance = action.traversal().providerLink().orElseThrow();
        check(
                provenance.domain() == NavigationDomains.GROUND
                        && provenance.source() != 0
                        && provenance.reference() != 0,
                "Java generated provenance survives FFM");
        check(agent.pendingAction().orElseThrow().equals(action), "Java polling preserves action clock");
        var stale = new PendingNavigationAction(
                agent,
                action.executionId(),
                action.requestId() + 1,
                action.segmentIndex(),
                action.elapsedSeconds(),
                action.timeoutSeconds(),
                action.traversal(),
                action.requireLandingSupport(),
                action.brakingRequested());
        rejected(() -> agent.completeAction(stale, NavigationActionOutcome.SUCCEEDED));
        if (outcome == 4) {
            agent.cancel();
            check(agent.pendingAction().isEmpty(), "Java cancellation retires action");
        } else {
            var flight = fly(sdk, agent, action, state, scene);
            var support = outcome == 1
                    ? MovementSupport.UNSUPPORTED
                    : outcome == 2 ? MovementSupport.UNKNOWN : MovementSupport.SUPPORTED;
            var landed = resting(outcome == 3 ? action.traversal().takeoff() : flight.position(), support);
            // The host resolves impact explicitly. Native success still revalidates fresh landing/support.
            agent.completeAction(action, NavigationActionOutcome.SUCCEEDED);
            var frame = agent.update(landed, TICK);
            if (outcome != 0) check(frame.state() == NavigationEngineAgentState.FAILED, "Java fresh landing refusal");
            else {
                check(!frame.movement().valid(), "Java acknowledgement cannot spend a second movement tick");
                finish(agent, integrate(landed, frame), arrival, .1F * scene.scale());
            }
        }
        rejected(() -> agent.completeAction(action, NavigationActionOutcome.SUCCEEDED));
    }

    static void run() {
        var sdk = RGN.loadDefault();
        for (int outcome = 0; outcome < 5; ++outcome)
            for (float scale : new float[] {.5F, 1.F, 2.F})
                for (float offset : new float[] {-32.F, 32.F})
                    for (boolean rotated : new boolean[] {false, true})
                        for (boolean reverse : new boolean[] {false, true})
                            exercise(sdk, new Scene(scale, offset, rotated, reverse), outcome);
        System.out.println("java_generated_ground_arrivals=24 unsupported=24 unknown=24 wrong_landing=24 cancelled=24");
    }

    public static void main(String[] args) {
        run();
    }
}
