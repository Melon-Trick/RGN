package fr.vriege.beyondthestar.platform.minecraft.camera;

import fr.vriege.beyondthestar.platform.minecraft.contract.CameraActuation;
import fr.vriege.beyondthestar.platform.minecraft.contract.CameraIntent;
import fr.vriege.beyondthestar.platform.minecraft.contract.PlayerFrame;
import fr.vriege.beyondthestar.platform.minecraft.contract.WorldVector;

/** Stateful critically damped camera controller with independent yaw and pitch rate limits. */
public final class SmoothCameraController {
    private double yawVelocity;
    private double pitchVelocity;

    public CameraActuation update(CameraIntent intent, PlayerFrame frame) {
        if (!intent.active()) {
            yawVelocity = 0.0;
            pitchVelocity = 0.0;
            return new CameraActuation(frame.yawDegrees(), frame.pitchDegrees(), false);
        }

        WorldVector direction = intent.lookDirection().normalized();
        if (direction.equals(WorldVector.ZERO)) {
            return new CameraActuation(frame.yawDegrees(), frame.pitchDegrees(), false);
        }

        double targetYaw = Math.toDegrees(Math.atan2(-direction.x(), direction.z()));
        double horizontalLength = Math.sqrt(direction.horizontalLengthSquared());
        double targetPitch = -Math.toDegrees(Math.atan2(direction.y(), horizontalLength));
        targetPitch = Math.max(-90.0, Math.min(90.0, targetPitch));

        SmoothResult yaw = smoothAngle(
            frame.yawDegrees(),
            targetYaw,
            yawVelocity,
            intent.responseTimeSeconds(),
            intent.maximumYawSpeedDegrees(),
            frame.deltaSeconds());
        SmoothResult pitch = smoothLinear(
            frame.pitchDegrees(),
            targetPitch,
            pitchVelocity,
            intent.responseTimeSeconds(),
            intent.maximumPitchSpeedDegrees(),
            frame.deltaSeconds());
        yawVelocity = yaw.velocity();
        pitchVelocity = pitch.velocity();
        return new CameraActuation(
            (float) wrapDegrees(yaw.value()),
            (float) Math.max(-90.0, Math.min(90.0, pitch.value())),
            true);
    }

    private static SmoothResult smoothAngle(
        double current,
        double target,
        double velocity,
        double responseTime,
        double maximumSpeed,
        double deltaTime
    ) {
        double unwrappedTarget = current + wrapDegrees(target - current);
        return smoothLinear(
            current, unwrappedTarget, velocity, responseTime, maximumSpeed, deltaTime);
    }

    private static SmoothResult smoothLinear(
        double current,
        double target,
        double velocity,
        double responseTime,
        double maximumSpeed,
        double deltaTime
    ) {
        double smoothTime = Math.max(1.0E-4, responseTime);
        double omega = 2.0 / smoothTime;
        double x = omega * deltaTime;
        double exponential = 1.0 / (1.0 + x + 0.48 * x * x + 0.235 * x * x * x);
        double change = current - target;
        double maximumChange = maximumSpeed * smoothTime;
        change = Math.max(-maximumChange, Math.min(maximumChange, change));
        double adjustedTarget = current - change;
        double temporary = (velocity + omega * change) * deltaTime;
        double nextVelocity = (velocity - omega * temporary) * exponential;
        double output = adjustedTarget + (change + temporary) * exponential;
        return new SmoothResult(output, nextVelocity);
    }

    private static double wrapDegrees(double angle) {
        double wrapped = angle % 360.0;
        if (wrapped >= 180.0) {
            wrapped -= 360.0;
        } else if (wrapped < -180.0) {
            wrapped += 360.0;
        }
        return wrapped;
    }

    private record SmoothResult(double value, double velocity) {}
}
