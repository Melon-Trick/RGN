package fr.vriege.beyondthestar.platform.minecraft.camera.rotation.strategy;

import fr.vriege.beyondthestar.platform.minecraft.camera.rotation.RotationConstraints;
import fr.vriege.beyondthestar.platform.minecraft.camera.rotation.RotationSmoothingStrategy;
import fr.vriege.beyondthestar.platform.minecraft.camera.rotation.RotationStep;

abstract class StatefulRotationStrategy implements RotationSmoothingStrategy {
    protected double velocity;
    protected double acceleration;

    @Override
    public void reset() {
        velocity = 0.0;
        acceleration = 0.0;
    }

    protected final RotationStep towardDesired(
            double current, double desired, double deltaSeconds, RotationConstraints constraints) {
        double maximumChange = constraints.maximumSpeedDegrees() * deltaSeconds;
        double change = Math.clamp(desired - current, -maximumChange, maximumChange);
        double nextVelocity = change / deltaSeconds;
        double nextAcceleration = (nextVelocity - velocity) / deltaSeconds;
        velocity = nextVelocity;
        acceleration = nextAcceleration;
        return new RotationStep(current + change, velocity, acceleration);
    }

    protected final RotationStep fromKinematics(double angle, double nextVelocity, double nextAcceleration) {
        velocity = nextVelocity;
        acceleration = nextAcceleration;
        return new RotationStep(angle, velocity, acceleration);
    }

    protected final RotationStep settled(double target) {
        velocity = 0.0;
        acceleration = 0.0;
        return new RotationStep(target, 0.0, 0.0);
    }

    protected static boolean crossed(double current, double target, double next) {
        double before = target - current;
        double after = target - next;
        return before != 0.0 && Math.signum(before) != Math.signum(after);
    }
}
