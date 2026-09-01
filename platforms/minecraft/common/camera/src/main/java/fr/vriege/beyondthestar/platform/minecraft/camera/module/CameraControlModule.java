package fr.vriege.beyondthestar.platform.minecraft.camera.module;

import fr.vriege.beyondthestar.platform.minecraft.camera.config.CameraFollowConfig;
import fr.vriege.beyondthestar.platform.minecraft.camera.config.MovementCameraPolicy;
import fr.vriege.beyondthestar.platform.minecraft.camera.controller.SmoothCameraController;
import fr.vriege.beyondthestar.platform.minecraft.camera.rotation.RotationSmoothingProfile;
import fr.vriege.beyondthestar.platform.minecraft.contract.player.PlayerFrame;
import fr.vriege.beyondthestar.platform.minecraft.event.camera.CameraActuationEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.camera.CameraIntentEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.player.PlayerFrameEvent;
import fr.vriege.beyondthestar.platform.minecraft.runtime.EventRouter;
import fr.vriege.beyondthestar.platform.minecraft.runtime.PlatformModule;
import java.util.Objects;

public final class CameraControlModule implements PlatformModule {
    private final MovementCameraPolicy followPolicy;
    private final SmoothCameraController controller;
    private PlayerFrame latestFrame;

    public CameraControlModule(CameraFollowConfig config) {
        CameraFollowConfig selected = Objects.requireNonNull(config, "config");
        followPolicy = new MovementCameraPolicy(selected);
        controller = new SmoothCameraController(selected);
    }

    public RotationSmoothingProfile yawProfile() {
        return controller.yawProfile();
    }

    public RotationSmoothingProfile pitchProfile() {
        return controller.pitchProfile();
    }

    public void setProfiles(RotationSmoothingProfile yawProfile, RotationSmoothingProfile pitchProfile) {
        controller.setProfiles(yawProfile, pitchProfile);
    }

    public void setProfile(RotationSmoothingProfile profile) {
        controller.setProfile(profile);
    }

    @Override
    public void install(EventRouter router) {
        followPolicy.install(router);
        router.subscribe(PlayerFrameEvent.class, 100, (event, publisher) -> latestFrame = event.frame());
        router.subscribe(CameraIntentEvent.class, 0, (event, publisher) -> {
            if (latestFrame == null) {
                return;
            }
            publisher.publish(
                    new CameraActuationEvent(event.sequence(), controller.update(event.intent(), latestFrame)));
        });
    }
}
