package fr.vriege.beyondthestar.platform.minecraft.event;

@FunctionalInterface
public interface PlatformEventListener<E extends PlatformEvent> {
    void onEvent(E event, EventPublisher publisher);
}
