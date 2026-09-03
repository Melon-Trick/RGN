package fr.vriege.beyondthestar.platform.minecraft.testkit;

import static org.junit.jupiter.api.Assertions.assertTrue;

import fr.vriege.beyondthestar.platform.minecraft.camera.config.CameraFollowConfig;
import fr.vriege.beyondthestar.platform.minecraft.camera.controller.SmoothCameraController;
import fr.vriege.beyondthestar.platform.minecraft.camera.rotation.RotationSmoothingProfile;
import fr.vriege.beyondthestar.platform.minecraft.contract.camera.CameraActuation;
import fr.vriege.beyondthestar.platform.minecraft.contract.camera.CameraIntent;
import fr.vriege.beyondthestar.platform.minecraft.contract.player.PlayerFrame;
import fr.vriege.beyondthestar.platform.minecraft.contract.world.WorldVector;
import org.junit.jupiter.api.Test;

final class SmoothCameraControllerTest {
    @Test
    void approachesTargetWithoutSnappingPastRateLimit() {
        SmoothCameraController controller = new SmoothCameraController();
        PlayerFrame frame =
                new PlayerFrame(0L, 0.05F, WorldVector.ZERO, WorldVector.ZERO, 0.0F, 0.0F, true, false, false);
        CameraIntent intent = new CameraIntent(new WorldVector(-1.0, 0.0, 0.0), 0.28F, 120.0F, 90.0F, true);

        CameraActuation output = controller.update(intent, frame);

        assertTrue(output.active());
        assertTrue(output.yawDegrees() > 0.0F);
        assertTrue(output.yawDegrees() <= 6.0F);
    }

    @Test
    void choosesTheShortestWrappedYawPath() {
        CameraFollowConfig config = CameraFollowConfig.defaults()
                .withProfiles(RotationSmoothingProfile.constantSpeed(), RotationSmoothingProfile.constantSpeed());
        SmoothCameraController controller = new SmoothCameraController(config);
        PlayerFrame frame =
                new PlayerFrame(0L, 0.05F, WorldVector.ZERO, WorldVector.ZERO, 179.0F, 0.0F, true, false, false);
        double yaw = -179.0;
        WorldVector direction = new WorldVector(-Math.sin(Math.toRadians(yaw)), 0.0, Math.cos(Math.toRadians(yaw)));
        CameraIntent intent = new CameraIntent(direction, 0.28F, 120.0F, 90.0F, true);

        CameraActuation output = controller.update(intent, frame);

        assertTrue(output.yawDegrees() > 179.0F);
        assertTrue(output.yawDegrees() <= 181.0F);
    }

    @Test
    void canReplaceProfilesAndTrackAChangedTargetWithoutInvalidAngles() {
        SmoothCameraController controller = new SmoothCameraController();
        PlayerFrame frame =
                new PlayerFrame(0L, 0.05F, WorldVector.ZERO, WorldVector.ZERO, 0.0F, 0.0F, true, false, false);
        CameraIntent right = new CameraIntent(new WorldVector(-1.0, 0.0, 0.0), 0.28F, 240.0F, 160.0F, true);
        CameraActuation first = controller.update(right, frame);
        controller.setProfiles(
                RotationSmoothingProfile.spring(4.0, 0.7),
                RotationSmoothingProfile.timed(
                        fr.vriege.beyondthestar.platform.minecraft.camera.rotation.EasingCurve.SMOOTHERSTEP, 0.3));
        PlayerFrame changedFrame = new PlayerFrame(
                1L,
                0.05F,
                WorldVector.ZERO,
                WorldVector.ZERO,
                first.yawDegrees(),
                first.pitchDegrees(),
                true,
                false,
                false);
        CameraActuation changed = controller.update(
                new CameraIntent(new WorldVector(0.0, 1.0, 1.0), 0.28F, 240.0F, 160.0F, true), changedFrame);

        assertTrue(Float.isFinite(changed.yawDegrees()));
        assertTrue(Float.isFinite(changed.pitchDegrees()));
        assertTrue(changed.pitchDegrees() >= -90.0F && changed.pitchDegrees() <= 90.0F);
    }

    @Test
    void keepsYawStableForAnAlmostVerticalTarget() {
        SmoothCameraController controller = new SmoothCameraController();
        PlayerFrame frame =
                new PlayerFrame(0L, 0.05F, WorldVector.ZERO, WorldVector.ZERO, 73.0F, 0.0F, true, false, false);

        CameraActuation output =
                controller.update(new CameraIntent(new WorldVector(0.0, 1.0, 0.0), 0.14F, 360.0F, 260.0F, true), frame);

        assertTrue(Math.abs(output.yawDegrees() - 73.0F) < 1.0E-4F);
        assertTrue(output.pitchDegrees() < 0.0F);
    }

    @Test
    void filtersAnAbruptLookAheadReversalBeforeItReachesTheRotationStrategy() {
        CameraFollowConfig config = CameraFollowConfig.defaults()
                .withProfiles(RotationSmoothingProfile.constantSpeed(), RotationSmoothingProfile.constantSpeed());
        SmoothCameraController controller = new SmoothCameraController(config);
        CameraIntent intent = new CameraIntent(new WorldVector(-1.0, 0.0, 0.0), 0.28F, 120.0F, 90.0F, true);
        PlayerFrame firstFrame =
                new PlayerFrame(0L, 0.05F, WorldVector.ZERO, WorldVector.ZERO, 0.0F, 0.0F, true, false, false);
        CameraActuation first = controller.update(intent, firstFrame);
        PlayerFrame secondFrame = new PlayerFrame(
                1L,
                0.05F,
                WorldVector.ZERO,
                WorldVector.ZERO,
                first.yawDegrees(),
                first.pitchDegrees(),
                true,
                false,
                false);

        CameraActuation second = controller.update(
                new CameraIntent(new WorldVector(1.0, 0.0, 0.0), 0.28F, 120.0F, 90.0F, true), secondFrame);

        assertTrue(second.yawDegrees() > first.yawDegrees());
        assertTrue(second.yawDegrees() - first.yawDegrees() <= 6.0F);
    }
}
