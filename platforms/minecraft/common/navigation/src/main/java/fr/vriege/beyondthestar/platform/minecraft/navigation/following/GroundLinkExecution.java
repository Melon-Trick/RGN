package fr.vriege.beyondthestar.platform.minecraft.navigation.following;

import fr.vriege.beyondthestar.navigation.NavigationActions;
import fr.vriege.beyondthestar.navigation.NavigationDomains;
import fr.vriege.beyondthestar.navigation.trajectory.MotionPlanAction;
import fr.vriege.beyondthestar.platform.minecraft.contract.movement.MovementMode;
import fr.vriege.beyondthestar.platform.minecraft.contract.player.PlayerFrame;
import fr.vriege.beyondthestar.platform.minecraft.contract.world.WorldVector;
import fr.vriege.beyondthestar.platform.minecraft.movement.primitive.MovementPhysics;
import java.util.Objects;

/**
 * Minecraft's physical execution of one explicitly selected native Ground link.
 * Never projects, simplifies or advances a route. The Engine owns action identity, timeout and
 * final corridor validation; this adapter only requests keys and observes actual ground contact.
 * Storage and per-tick work are constant. A new native execution needs a new instance.
 */
final class GroundLinkExecution {
    private final WorldVector landing;
    private final MovementMode mode;
    private final double landingRadius;
    private final double verticalTolerance;
    private boolean airborne;

    GroundLinkExecution(
            MotionPlanAction action, MovementPhysics physics, double landingRadius, double verticalResolution) {
        mode = mode(action, physics);
        landing = point(action.landing());
        if (!Double.isFinite(landingRadius)
                || landingRadius <= 0.0
                || !Double.isFinite(verticalResolution)
                || verticalResolution <= 0.0) {
            throw new IllegalArgumentException("landing radius and raster resolution must be positive");
        }
        this.landingRadius = landingRadius;
        // Native support heights are rasterized, while Minecraft reports exact collision heights.
        verticalTolerance = physics.verticalTolerance() + verticalResolution;
    }

    static MovementMode mode(MotionPlanAction action, MovementPhysics physics) {
        Objects.requireNonNull(action, "action");
        Objects.requireNonNull(physics, "physics");
        if (action.action() != NavigationActions.GROUND_LINK
                || action.providerLink().isEmpty()
                || action.providerLink().orElseThrow().domain() != NavigationDomains.GROUND) {
            throw new IllegalArgumentException("Minecraft requires an explicit native Ground link");
        }
        WorldVector delta = point(action.landing()).subtract(point(action.takeoff()));
        double distance = Math.hypot(delta.x(), delta.z());
        if (distance > physics.maximumJumpDistance()
                || delta.y() > physics.maximumJumpRise() + physics.verticalTolerance()
                || -delta.y() > physics.maximumFallDistance() + physics.verticalTolerance()) {
            throw new IllegalArgumentException("selected Ground link exceeds the live Minecraft physics envelope");
        }
        // Even a level link can cross a gap. Only continuous native spans imply ordinary walking.
        return -delta.y() > physics.maximumStepHeight() + physics.verticalTolerance()
                ? MovementMode.FALL
                : MovementMode.JUMP;
    }

    Observation observe(PlayerFrame frame) {
        airborne |= !frame.onGround();
        WorldVector delta = landing.subtract(frame.position());
        boolean arrived = airborne
                && frame.onGround()
                && Math.hypot(delta.x(), delta.z()) <= landingRadius
                && Math.abs(delta.y()) <= verticalTolerance;
        return new Observation(
                landing,
                delta.normalizedHorizontal(),
                mode,
                mode == MovementMode.JUMP && !airborne && frame.onGround(),
                arrived);
    }

    private static WorldVector point(fr.vriege.beyondthestar.geometry.Vec3 value) {
        return new WorldVector(value.x(), value.z(), value.y());
    }

    record Observation(WorldVector target, WorldVector direction, MovementMode mode, boolean jump, boolean landed) {}
}
