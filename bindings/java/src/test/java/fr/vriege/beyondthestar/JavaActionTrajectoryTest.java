package fr.vriege.beyondthestar;

import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.navigation.engine.NavigationTransitionMotion;
import fr.vriege.beyondthestar.runtime.NativeException;
import fr.vriege.beyondthestar.runtime.NativeStatus;
import java.util.List;

final class JavaActionTrajectoryTest {
    private JavaActionTrajectoryTest() {}

    private static void check(boolean value, String message) {
        if (!value) throw new AssertionError(message);
    }

    static void run() {
        var sdk = BeyondTheStars.loadDefault();
        try (var curve = sdk.actionTrajectory(
                Vec3.ZERO,
                new Vec3(4, 0, 0),
                0,
                p -> p.motion(NavigationTransitionMotion.BALLISTIC)
                        .durationSeconds(2)
                        .gravity(new Vec3(0, 0, -2))
                        .entryDirection(new Vec3(1, 0, 1))
                        .maximumSpeed(3))) {
            check(curve.durationSeconds() == 2, "native duration");
            check(curve.sample(1).position().equals(new Vec3(2, 0, 1)), "native apex");
            check(curve.sample(2).velocity().equals(new Vec3(2, 0, -2)), "pre-contact velocity");
            boolean refused = false;
            try {
                curve.sample(Float.NaN);
            } catch (NativeException expected) {
                refused = expected.status() == NativeStatus.INVALID_ARGUMENT;
            }
            check(refused, "nonfinite time");
        }
        try (var rail = sdk.actionTrajectory(
                Vec3.ZERO,
                new Vec3(1, 1, 0),
                4,
                p -> p.motion(NavigationTransitionMotion.GUIDED)
                        .maximumSpeed(1)
                        .guidePoints(List.of(Vec3.ZERO, Vec3.ZERO, new Vec3(1, 0, 0), new Vec3(1, 1, 0))))) {
            check(
                    rail.durationSeconds() == 2 && rail.sample(1).velocity().equals(new Vec3(0, 1, 0)),
                    "native rail corner");
        }
    }
}
