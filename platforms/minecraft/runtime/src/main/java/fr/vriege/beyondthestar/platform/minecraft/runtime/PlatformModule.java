package fr.vriege.beyondthestar.platform.minecraft.runtime;

@FunctionalInterface
public interface PlatformModule {
    void install(EventRouter router);
}
