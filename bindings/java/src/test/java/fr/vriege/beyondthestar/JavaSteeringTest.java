package fr.vriege.beyondthestar;

import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.navigation.steering.SteeringMode;
import fr.vriege.beyondthestar.navigation.steering.SteeringObservation;

/** Executes the real native steering evaluator through the versioned table. */
final class JavaSteeringTest {
    private JavaSteeringTest() {}

    static void run() {
        var sdk = BeyondTheStars.loadDefault();
        var observation = new SteeringObservation(Vec3.ZERO, Vec3.ZERO, new Vec3(1, 0, 0));
        for (var mode : SteeringMode.values()) {
            var velocity = sdk.steer(
                    observation, s -> s.mode(mode).target(new Vec3(2, 0, 0)).maximumSpeed(3));
            float speed = (float)
                    Math.sqrt(velocity.x() * velocity.x() + velocity.y() * velocity.y() + velocity.z() * velocity.z());
            if (speed > 3.00001f) throw new AssertionError("speed limit ignored");
        }
        if (sdk.steer(observation, s -> s.mode(SteeringMode.FLEE).target(new Vec3(2, 0, 0)))
                        .x()
                >= 0) throw new AssertionError("native fleeing direction wrong");
        if (sdk.steer(
                                observation,
                                s -> s.mode(SteeringMode.PURSUE)
                                        .target(new Vec3(4, 0, 0))
                                        .targetVelocity(new Vec3(0, 1, 0)))
                        .y()
                <= 0) throw new AssertionError("native prediction ignored");
        if (!sdk.steer(observation, s -> s.mode(SteeringMode.FLEE).target(new Vec3(20, 0, 0)))
                .equals(Vec3.ZERO)) throw new AssertionError("safe distance ignored");
        try {
            sdk.steer(observation, s -> s.responseSeconds(0));
            throw new AssertionError("invalid configuration accepted");
        } catch (IllegalArgumentException expected) {
        }
    }
}
