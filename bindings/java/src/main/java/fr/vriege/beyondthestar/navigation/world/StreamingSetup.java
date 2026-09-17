package fr.vriege.beyondthestar.navigation.world;

import fr.vriege.beyondthestar.navigation.events.NavigationEvents;
import java.util.Objects;

/** Fluent residency policy and event sink; native creation retains the selected sink. */
public final class StreamingSetup {
    private StreamingConfig config = StreamingConfig.defaults();
    private NavigationEvents events;
    /** Starts from native defaults. */
    public StreamingSetup() {}
    /** Sets all residency options.
     * @param value policy
     * @return this setup */
    public StreamingSetup config(StreamingConfig value) {
        config = Objects.requireNonNull(value);
        return this;
    }
    /** Sets the resident chunk limit.
     * @param value positive count
     * @return this setup */
    public StreamingSetup maximumLoadedChunks(long value) {
        return config(new StreamingConfig(value, config.memoryBudgetBytes(), config.maximumConnectionGap()));
    }
    /** Sets the residency estimate budget.
     * @param value positive bytes
     * @return this setup */
    public StreamingSetup memoryBudgetBytes(long value) {
        return config(new StreamingConfig(config.maximumLoadedChunks(), value, config.maximumConnectionGap()));
    }
    /** Sets cross-chunk connection tolerance.
     * @param value nonnegative distance
     * @return this setup */
    public StreamingSetup maximumConnectionGap(float value) {
        return config(new StreamingConfig(config.maximumLoadedChunks(), config.memoryBudgetBytes(), value));
    }
    /** Sets an optional event stream.
     * @param value sink or null
     * @return this setup */
    public StreamingSetup events(NavigationEvents value) {
        events = value;
        return this;
    }
    /** Reads configured policy.
     * @return policy */
    public StreamingConfig config() {
        return config;
    }
    /** Reads selected sink.
     * @return sink or null */
    public NavigationEvents events() {
        return events;
    }
}
