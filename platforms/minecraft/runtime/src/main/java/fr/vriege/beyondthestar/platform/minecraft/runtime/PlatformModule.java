package fr.vriege.beyondthestar.platform.minecraft.runtime;

/** Installs one cohesive set of event handlers before a runtime is sealed. */
@FunctionalInterface
public interface PlatformModule {
    void install(EventRouter router);
}
