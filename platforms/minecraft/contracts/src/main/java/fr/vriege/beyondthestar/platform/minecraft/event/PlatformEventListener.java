package fr.vriege.beyondthestar.platform.minecraft.event;

/** Typed synchronous listener used by the deterministic client-tick event router. */
@FunctionalInterface
public interface PlatformEventListener<E extends PlatformEvent> {
    void onEvent(E event, EventPublisher publisher);
}
