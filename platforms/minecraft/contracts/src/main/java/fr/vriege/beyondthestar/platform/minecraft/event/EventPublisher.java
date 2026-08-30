package fr.vriege.beyondthestar.platform.minecraft.event;

@FunctionalInterface
public interface EventPublisher {
    void publish(PlatformEvent event);
}
