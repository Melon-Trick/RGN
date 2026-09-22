package fr.vriege.beyondthestar.navigation.query;

/** Fluent native batch limits. */
public final class PathBatchSetup {
    private long maximumQueries;
    private long maximumResultBytes;
    private long workerCount;
    /** Creates shared defaults. */
    public PathBatchSetup() {
        var defaults = PathBatchConfig.defaults();
        maximumQueries = defaults.maximumQueries();
        maximumResultBytes = defaults.maximumResultBytes();
        workerCount = defaults.workerCount();
    }
    /** Sets the admitted request limit.
     * @param value positive limit
     * @return this setup */
    public PathBatchSetup maximumQueries(long value) {
        maximumQueries = value;
        return this;
    }
    /** Sets the retained payload allowance, excluding backend scratch.
     * @param value bytes
     * @return this setup */
    public PathBatchSetup maximumResultBytes(long value) {
        maximumResultBytes = value;
        return this;
    }
    /** Sets parallel query count. Providers and callbacks must support concurrency.
     * @param value count
     * @return this setup */
    public PathBatchSetup workerCount(long value) {
        workerCount = value;
        return this;
    }
    /** Captures validated settings.
     * @return configuration */
    public PathBatchConfig settings() {
        return new PathBatchConfig(maximumQueries, maximumResultBytes, workerCount);
    }
}
