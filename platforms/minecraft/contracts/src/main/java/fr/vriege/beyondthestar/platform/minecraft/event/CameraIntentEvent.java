package fr.vriege.beyondthestar.platform.minecraft.event;

import fr.vriege.beyondthestar.platform.minecraft.contract.CameraIntent;
import java.util.Objects;

/** Carries an optional view policy request independently of movement. */
public record CameraIntentEvent(long sequence, CameraIntent intent) implements PlatformEvent {
    public CameraIntentEvent {
        Objects.requireNonNull(intent, "intent");
    }
}
