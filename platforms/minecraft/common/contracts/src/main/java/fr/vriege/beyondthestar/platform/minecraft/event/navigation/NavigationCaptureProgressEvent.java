package fr.vriege.beyondthestar.platform.minecraft.event.navigation;

import fr.vriege.beyondthestar.platform.minecraft.event.PlatformEvent;

public record NavigationCaptureProgressEvent(long sequence, long requestId, double progress, long triangleCount)
        implements PlatformEvent {
    public NavigationCaptureProgressEvent {
        if (!Double.isFinite(progress) || progress < 0.0 || progress > 1.0) {
            throw new IllegalArgumentException("progress must be finite and in [0, 1]");
        }
        if (triangleCount < 0L) {
            throw new IllegalArgumentException("triangleCount cannot be negative");
        }
    }
}
