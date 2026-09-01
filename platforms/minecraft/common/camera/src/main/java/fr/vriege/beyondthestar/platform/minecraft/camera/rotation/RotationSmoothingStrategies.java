package fr.vriege.beyondthestar.platform.minecraft.camera.rotation;

import fr.vriege.beyondthestar.platform.minecraft.camera.rotation.strategy.ConstantSpeedRotationStrategy;
import fr.vriege.beyondthestar.platform.minecraft.camera.rotation.strategy.CriticallyDampedRotationStrategy;
import fr.vriege.beyondthestar.platform.minecraft.camera.rotation.strategy.DampedSpringRotationStrategy;
import fr.vriege.beyondthestar.platform.minecraft.camera.rotation.strategy.ExponentialRotationStrategy;
import fr.vriege.beyondthestar.platform.minecraft.camera.rotation.strategy.JerkLimitedRotationStrategy;
import fr.vriege.beyondthestar.platform.minecraft.camera.rotation.strategy.SnapRotationStrategy;
import fr.vriege.beyondthestar.platform.minecraft.camera.rotation.strategy.TimedEasingRotationStrategy;
import java.util.Objects;

/** Explicit strategy factory used by camera composition roots and tools. */
public final class RotationSmoothingStrategies {
    private RotationSmoothingStrategies() {}

    public static RotationSmoothingStrategy create(RotationSmoothingProfile profile) {
        Objects.requireNonNull(profile, "profile");
        return switch (profile.mode()) {
            case SNAP -> new SnapRotationStrategy();
            case CONSTANT_SPEED -> new ConstantSpeedRotationStrategy();
            case EXPONENTIAL -> new ExponentialRotationStrategy();
            case TIMED_EASING -> new TimedEasingRotationStrategy(profile.easingCurve(), profile.durationSeconds());
            case CRITICALLY_DAMPED -> new CriticallyDampedRotationStrategy();
            case DAMPED_SPRING ->
                new DampedSpringRotationStrategy(profile.naturalFrequencyHertz(), profile.dampingRatio());
            case JERK_LIMITED -> new JerkLimitedRotationStrategy();
        };
    }
}
