package fr.vriege.beyondthestar.navigation.world;

import java.util.Objects;
import java.util.function.Consumer;

/** Fluent Surface residency policy. */
public final class SurfaceStreamingSetup {
    private SurfaceStreamingConfig config = SurfaceStreamingConfig.defaults();
    /** Starts from native defaults. */
    public SurfaceStreamingSetup() {}
    /** Replaces all settings.
     * @param value selected policy
     * @return this setup */
    public SurfaceStreamingSetup config(SurfaceStreamingConfig value) {
        config = Objects.requireNonNull(value);
        return this;
    }
    /** Reads the configured policy.
     * @return immutable policy */
    public SurfaceStreamingConfig config() {
        return config;
    }
    /** Sets the resident tile count.
     * @param value positive limit
     * @return this setup */
    public SurfaceStreamingSetup maximumLoadedTiles(long value) {
        return config(new SurfaceStreamingConfig(value, config.memoryBudgetBytes(), config.transitions()));
    }
    /** Sets the residency estimate budget.
     * @param value positive byte count
     * @return this setup */
    public SurfaceStreamingSetup memoryBudgetBytes(long value) {
        return config(new SurfaceStreamingConfig(config.maximumLoadedTiles(), value, config.transitions()));
    }
    /** Configures automatic transitions synchronously.
     * @param configure native transition policy
     * @return this setup */
    public SurfaceStreamingSetup transitions(Consumer<TransitionGenerationSetup> configure) {
        var setup = new TransitionGenerationSetup().config(config.transitions());
        Objects.requireNonNull(configure).accept(setup);
        return config(
                new SurfaceStreamingConfig(config.maximumLoadedTiles(), config.memoryBudgetBytes(), setup.config()));
    }
}
