package fr.vriege.beyondthestar.platform.minecraft.camera.controller;

import fr.vriege.beyondthestar.platform.minecraft.camera.config.CameraFollowConfig;
import fr.vriege.beyondthestar.platform.minecraft.camera.rotation.RotationConstraints;
import fr.vriege.beyondthestar.platform.minecraft.camera.rotation.RotationSmoothingProfile;
import fr.vriege.beyondthestar.platform.minecraft.camera.rotation.RotationSmoothingStrategies;
import fr.vriege.beyondthestar.platform.minecraft.camera.rotation.RotationSmoothingStrategy;
import fr.vriege.beyondthestar.platform.minecraft.camera.rotation.RotationStep;
import fr.vriege.beyondthestar.platform.minecraft.contract.camera.CameraActuation;
import fr.vriege.beyondthestar.platform.minecraft.contract.camera.CameraIntent;
import fr.vriege.beyondthestar.platform.minecraft.contract.player.PlayerFrame;
import fr.vriege.beyondthestar.platform.minecraft.contract.world.WorldVector;
import java.util.Objects;

/** Coordinates independent yaw and pitch strategies while preserving Minecraft angle semantics. */
public final class SmoothCameraController {
    private final CameraFollowConfig config;
    private RotationSmoothingProfile yawProfile;
    private RotationSmoothingProfile pitchProfile;
    private RotationSmoothingStrategy yawStrategy;
    private RotationSmoothingStrategy pitchStrategy;

    public SmoothCameraController() {
        this(CameraFollowConfig.defaults());
    }

    public SmoothCameraController(CameraFollowConfig config) {
        this.config = Objects.requireNonNull(config, "config");
        setProfiles(config.yawProfile(), config.pitchProfile());
    }

    public RotationSmoothingProfile yawProfile() {
        return yawProfile;
    }

    public RotationSmoothingProfile pitchProfile() {
        return pitchProfile;
    }

    public void setProfiles(RotationSmoothingProfile selectedYaw, RotationSmoothingProfile selectedPitch) {
        yawProfile = Objects.requireNonNull(selectedYaw, "selectedYaw");
        pitchProfile = Objects.requireNonNull(selectedPitch, "selectedPitch");
        yawStrategy = RotationSmoothingStrategies.create(yawProfile);
        pitchStrategy = RotationSmoothingStrategies.create(pitchProfile);
    }

    public void setProfile(RotationSmoothingProfile profile) {
        setProfiles(profile, profile);
    }

    public CameraActuation update(CameraIntent intent, PlayerFrame frame) {
        if (!intent.active()) {
            reset();
            return new CameraActuation(frame.yawDegrees(), frame.pitchDegrees(), false);
        }

        WorldVector direction = intent.lookDirection().normalized();
        if (direction.equals(WorldVector.ZERO)) {
            reset();
            return new CameraActuation(frame.yawDegrees(), frame.pitchDegrees(), false);
        }

        double horizontalLength = Math.sqrt(direction.horizontalLengthSquared());
        double targetYaw = horizontalLength > 1.0E-6
                ? Math.toDegrees(Math.atan2(-direction.x(), direction.z()))
                : frame.yawDegrees();
        double targetPitch = -Math.toDegrees(Math.atan2(direction.y(), horizontalLength));
        targetPitch = Math.max(-90.0, Math.min(90.0, targetPitch));

        RotationConstraints yawConstraints = new RotationConstraints(
                intent.responseTimeSeconds(),
                intent.maximumYawSpeedDegrees(),
                config.maximumYawAccelerationDegrees(),
                config.maximumYawJerkDegrees());
        RotationConstraints pitchConstraints = new RotationConstraints(
                intent.responseTimeSeconds(),
                intent.maximumPitchSpeedDegrees(),
                config.maximumPitchAccelerationDegrees(),
                config.maximumPitchJerkDegrees());
        double unwrappedTargetYaw = frame.yawDegrees() + wrapDegrees(targetYaw - frame.yawDegrees());
        RotationStep yaw =
                yawStrategy.update(frame.yawDegrees(), unwrappedTargetYaw, frame.deltaSeconds(), yawConstraints);
        RotationStep pitch =
                pitchStrategy.update(frame.pitchDegrees(), targetPitch, frame.deltaSeconds(), pitchConstraints);
        return new CameraActuation(
                (float) wrapDegrees(yaw.angleDegrees()), (float) Math.clamp(pitch.angleDegrees(), -90.0, 90.0), true);
    }

    public void reset() {
        yawStrategy.reset();
        pitchStrategy.reset();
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
}
