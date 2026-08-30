package fr.vriege.beyondthestar.platform.minecraft.event;

/** Publication capability passed to event handlers without exposing router mutation. */
@FunctionalInterface
public interface EventPublisher {
    void publish(PlatformEvent event);
}
