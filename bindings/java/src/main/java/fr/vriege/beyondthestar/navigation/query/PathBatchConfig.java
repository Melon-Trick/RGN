package fr.vriege.beyondthestar.navigation.query;

import fr.vriege.beyondthestar.internal.configuration.NavigationDefaults;
import java.util.Objects;
import java.util.function.Consumer;

/** Native batch limits. Payload quota is divided equally among admitted entries, excluding scratch.
 * @param maximumQueries maximum admitted requests
 * @param maximumResultBytes total retained result payload allowance
 * @param workerCount maximum parallel queries; callbacks must be thread-safe above one */
public record PathBatchConfig(long maximumQueries, long maximumResultBytes, long workerCount) {
    /** Validates positive limits. Native admission also requires room for its result headers. */
    public PathBatchConfig {
        if (maximumQueries <= 0 || maximumResultBytes <= 0 || workerCount <= 0 || workerCount > maximumQueries)
            throw new IllegalArgumentException("invalid path batch limits");
    }
    /** Shared native defaults.
     * @return defaults */
    public static PathBatchConfig defaults() {
        return new PathBatchConfig(
                NavigationDefaults.Pathfinding.Batch.MAXIMUM_QUERIES,
                NavigationDefaults.Pathfinding.Batch.MAXIMUM_RESULT_BYTES,
                NavigationDefaults.Pathfinding.Batch.WORKER_COUNT);
    }
    /** Applies a fluent configuration.
     * @param configure callback
     * @return immutable limits */
    public static PathBatchConfig configure(Consumer<PathBatchSetup> configure) {
        var setup = new PathBatchSetup();
        Objects.requireNonNull(configure).accept(setup);
        return setup.settings();
    }
}
