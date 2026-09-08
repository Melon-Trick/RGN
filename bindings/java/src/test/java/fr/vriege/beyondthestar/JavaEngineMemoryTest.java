package fr.vriege.beyondthestar;

import fr.vriege.beyondthestar.geometry.Bounds3;
import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.navigation.AgentProfile;
import fr.vriege.beyondthestar.navigation.NavigationDomains;
import fr.vriege.beyondthestar.navigation.engine.NavigationEngine;
import fr.vriege.beyondthestar.navigation.engine.NavigationEngineAgentState;
import fr.vriege.beyondthestar.navigation.engine.NavigationEngineConfig;
import fr.vriege.beyondthestar.navigation.engine.NavigationEngineRequest;
import fr.vriege.beyondthestar.navigation.engine.NavigationRegion;
import fr.vriege.beyondthestar.navigation.movement.MovementControllerConfig;
import fr.vriege.beyondthestar.navigation.movement.MovementState;
import fr.vriege.beyondthestar.navigation.world.VolumeConfig;
import fr.vriege.beyondthestar.runtime.NativeException;
import fr.vriege.beyondthestar.runtime.NativeStatus;
import java.time.Duration;
import java.util.ArrayList;
import java.util.List;

/** Checks memory-pressure failures across the real Java/FFM/C boundary. */
final class JavaEngineMemoryTest {
    private JavaEngineMemoryTest() {}

    static void run() {
        var sdk = BeyondTheStars.loadDefault();
        int refused = 0;
        int accepted = 0;
        try (var volume = sdk.createVolume(VolumeConfig.defaults(new Bounds3(Vec3.ZERO, new Vec3(2, 2, 2)), 0.5F))) {
            for (long budget = 128; budget <= 16384; budget += 32) {
                NavigationEngine created;
                try {
                    created = sdk.createNavigationEngine(
                            NavigationEngineConfig.defaults().withMaximumRetainedBytes(budget));
                } catch (NativeException failure) {
                    check(failure.status() == NativeStatus.OUT_OF_MEMORY, "unexpected construction failure");
                    continue;
                }
                try (var engine = created) {
                    NavigationRegion first = null;
                    for (int index = 0; index < 32; ++index) {
                        try {
                            var region = engine.addVolume(volume);
                            if (first == null) first = region;
                        } catch (NativeException failure) {
                            check(
                                    failure.status() == NativeStatus.BUDGET_EXCEEDED
                                            || failure.status() == NativeStatus.OUT_OF_MEMORY,
                                    "unexpected registration failure");
                            break;
                        }
                    }
                    if (first == null) continue;
                    // Consume the slack left by a refused region batch with competing agent tables.
                    for (int index = 0; index < 128; ++index) {
                        try {
                            // Engine owns these idle agents until close.
                            engine.createAgent(AgentProfile.defaults(), MovementControllerConfig.defaults());
                        } catch (NativeException failure) {
                            check(
                                    failure.status() == NativeStatus.BUDGET_EXCEEDED
                                            || failure.status() == NativeStatus.OUT_OF_MEMORY,
                                    "unexpected competing-agent admission failure");
                            break;
                        }
                    }
                    long before = engine.runtimeStats().retainedPayloadBytes();
                    try {
                        engine.removeRegion(first);
                        accepted++;
                    } catch (NativeException failure) {
                        check(failure.status() == NativeStatus.OUT_OF_MEMORY, "removal failure must cross FFM safely");
                        refused++;
                        check(
                                engine.runtimeStats().retainedPayloadBytes() == before,
                                "refused removal changed retention");
                        expectRemovalFailure(engine, first, NativeStatus.OUT_OF_MEMORY);
                        continue;
                    }
                    expectRemovalFailure(engine, first, NativeStatus.INVALID_ARGUMENT);
                }
            }
        }
        check(refused > 0 && accepted > 0, "sweep must exercise both admitted and refused removals");
        System.out.println("Java removal budget sweep: " + refused + " refused, " + accepted + " accepted");
        asyncReplacementAdmission(sdk);
        destinationAdmission(sdk);
    }

    private static void destinationAdmission(BeyondTheStars sdk) {
        Bounds3 bounds = new Bounds3(Vec3.ZERO, new Vec3(2, 2, 2));
        Vec3 start = new Vec3(0.5F, 0.5F, 0.5F);
        Vec3 destination = new Vec3(1, 1, 1);
        long limit = 65_536;
        var profile = AgentProfile.defaults().withDomains(List.of(NavigationDomains.VOLUME));
        try (var volume = sdk.createVolume(VolumeConfig.defaults(bounds, 0.5F));
                var engine = sdk.createNavigationEngine(
                        NavigationEngineConfig.defaults().withMaximumRetainedBytes(limit))) {
            engine.addVolume(volume);
            try (var agent = engine.createAgent(profile, MovementControllerConfig.defaults())) {
                agent.navigate(start, destination);
                long before = engine.runtimeStats().retainedPayloadBytes();
                boolean refused = false;
                int added = 0;
                try {
                    for (; added < 16_384; ++added) agent.appendDestination(destination);
                } catch (NativeException failure) {
                    check(isAdmissionFailure(failure), "unexpected waypoint admission failure");
                    refused = true;
                }
                long retained = engine.runtimeStats().retainedPayloadBytes();
                check(
                        refused && added > 0 && retained > before && retained <= limit,
                        "waypoint storage must participate in the shared Engine budget");
                var frame = agent.update(MovementState.stationaryAt(start), 0.05F);
                check(
                        frame.state() == NavigationEngineAgentState.MOVING
                                && frame.destination().equals(destination),
                        "refused append must preserve the current route and destination");
                agent.cancel();
                agent.navigate(start, destination);
                check(
                        agent.status().state() == NavigationEngineAgentState.MOVING,
                        "cancelling the queued destinations must allow a new request");
            }
        }
    }

    private static void asyncReplacementAdmission(BeyondTheStars sdk) {
        Bounds3 bounds = new Bounds3(Vec3.ZERO, new Vec3(2, 2, 2));
        Vec3 start = new Vec3(0.5F, 0.5F, 0.5F);
        Vec3 original = new Vec3(1, 1, 1);
        Vec3 replacement = new Vec3(1.5F, 1.5F, 1.5F);
        var profile = AgentProfile.defaults().withDomains(List.of(NavigationDomains.VOLUME));
        try (var volume = sdk.createVolume(VolumeConfig.defaults(bounds, 0.5F));
                var engine = sdk.createNavigationEngine(
                        NavigationEngineConfig.defaults().withMaximumRetainedBytes(65_536))) {
            engine.addVolume(volume);
            try (var agent = engine.createAgent(profile, MovementControllerConfig.defaults())) {
                agent.navigateThrough(start, List.of(original, replacement));
                // Completed public observers keep their admitted native request blocks alive.
                // Pressure comes from real API ownership, not an implementation-specific byte guess.
                var retained = new ArrayList<NavigationEngineRequest>();
                try (var pressureAgent = engine.createAgent(profile, MovementControllerConfig.defaults())) {
                    boolean saturated = false;
                    for (int index = 0; index < 1024; ++index) {
                        try {
                            var request = pressureAgent.navigateAsync(start, replacement);
                            retained.add(request);
                            check(request.await(Duration.ofSeconds(5)), "pressure request did not finish");
                            long deadline =
                                    System.nanoTime() + Duration.ofSeconds(5).toNanos();
                            while (engine.runtimeStats().runningJobs() != 0 && System.nanoTime() < deadline)
                                Thread.onSpinWait();
                            check(engine.runtimeStats().runningJobs() == 0, "pressure worker did not retire");
                        } catch (NativeException failure) {
                            check(isAdmissionFailure(failure), "unexpected pressure failure");
                            saturated = true;
                            break;
                        }
                    }
                    check(saturated, "retained request observers must exhaust their shared budget");
                    try (var unexpected = agent.navigateAsync(start, replacement)) {
                        throw new AssertionError(
                                "replacement unexpectedly bypassed shared admission: " + unexpected.id());
                    } catch (NativeException failure) {
                        check(isAdmissionFailure(failure), "unexpected replacement failure");
                    }
                    check(
                            agent.status().state() == NavigationEngineAgentState.MOVING,
                            "refused C/Java replacement stopped the previous route");
                } finally {
                    retained.forEach(NavigationEngineRequest::close);
                }
                engine.notifyChanged(bounds);
                long deadline = System.nanoTime() + Duration.ofSeconds(5).toNanos();
                var frame = agent.update(MovementState.stationaryAt(start), 0.05F);
                while (frame.state() == NavigationEngineAgentState.AWAITING_PATH && System.nanoTime() < deadline) {
                    Thread.onSpinWait();
                    frame = agent.update(MovementState.stationaryAt(start), 0.05F);
                }
                check(
                        frame.state() == NavigationEngineAgentState.MOVING
                                && frame.destination().equals(original),
                        "refused C/Java replacement changed the destination used by recovery");
            }
        }
    }

    private static boolean isAdmissionFailure(NativeException failure) {
        return failure.status() == NativeStatus.OUT_OF_MEMORY || failure.status() == NativeStatus.BUDGET_EXCEEDED;
    }

    private static void expectRemovalFailure(NavigationEngine engine, NavigationRegion region, NativeStatus status) {
        try {
            engine.removeRegion(region);
            throw new AssertionError("removal unexpectedly succeeded");
        } catch (NativeException failure) {
            check(failure.status() == status, "region lifetime changed after previous removal");
        }
    }

    private static void check(boolean condition, String message) {
        if (!condition) throw new AssertionError(message);
    }
}
