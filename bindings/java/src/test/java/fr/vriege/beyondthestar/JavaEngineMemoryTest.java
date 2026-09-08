package fr.vriege.beyondthestar;

import fr.vriege.beyondthestar.geometry.Bounds3;
import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.navigation.AgentProfile;
import fr.vriege.beyondthestar.navigation.engine.NavigationEngine;
import fr.vriege.beyondthestar.navigation.engine.NavigationEngineConfig;
import fr.vriege.beyondthestar.navigation.engine.NavigationRegion;
import fr.vriege.beyondthestar.navigation.movement.MovementControllerConfig;
import fr.vriege.beyondthestar.navigation.world.VolumeConfig;
import fr.vriege.beyondthestar.runtime.NativeException;
import fr.vriege.beyondthestar.runtime.NativeStatus;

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
