package fr.vriege.beyondthestar.platform.minecraft.event;

/** Marker for immutable events delivered in deterministic publication order. */
public interface PlatformEvent {
    long sequence();
}
