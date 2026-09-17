package fr.vriege.beyondthestar.navigation.events;

import java.util.Optional;

/** Ordered native envelope; monotonic timestamps have no wall-clock epoch.
 * @param sequence stream-local sequence
 * @param timestampNanoseconds native steady-clock timestamp
 * @param payload typed event
 */
public record NavigationEvent(long sequence, long timestampNanoseconds, Payload payload) {
    /** Core event payload families. */
    public sealed interface Payload permits Query, Chunk, Registry {}
    /** Native QueryPhase values in ABI order. */
    public enum QueryPhase {
        /** submitted. */
        SUBMITTED,
        /** started. */
        STARTED,
        /** finished. */
        FINISHED,
        /** rejected. */
        REJECTED
    }
    /** Native ChunkPhase values in ABI order. */
    public enum ChunkPhase {
        /** registered. */
        REGISTERED,
        /** unregistered. */
        UNREGISTERED,
        /** loaded. */
        LOADED,
        /** unloaded. */
        UNLOADED,
        /** load failed. */
        LOAD_FAILED
    }
    /** Native RegistryPhase values in ABI order. */
    public enum RegistryPhase {
        /** registered. */
        REGISTERED,
        /** unregistered. */
        UNREGISTERED,
        /** cleared. */
        CLEARED
    }
    /** Native RegistryKind values in ABI order. */
    public enum RegistryKind {
        /** planner. */
        PLANNER,
        /** cost. */
        COST,
        /** constraint. */
        CONSTRAINT,
        /** heuristic. */
        HEURISTIC,
        /** provider. */
        PROVIDER
    }
    /** Native PathOutcome values in ABI order. */
    public enum PathOutcome {
        /** success. */
        SUCCESS,
        /** partial. */
        PARTIAL,
        /** no path. */
        NO_PATH,
        /** invalid request. */
        INVALID_REQUEST,
        /** budget exceeded. */
        BUDGET_EXCEEDED,
        /** stale volume. */
        STALE_VOLUME,
        /** cancelled. */
        CANCELLED,
        /** timed out. */
        TIMED_OUT
    }
    /** Native query payload.
     * @param id native id
     * @param phase native phase
     * @param outcome native outcome
     */
    public record Query(long id, QueryPhase phase, Optional<PathOutcome> outcome) implements Payload {}
    /** Native chunk payload.
     * @param id native id
     * @param phase native phase
     * @param volumeCount native volumeCount
     */
    public record Chunk(long id, ChunkPhase phase, long volumeCount) implements Payload {}
    /** Native registry payload.
     * @param handle native handle
     * @param phase native phase
     * @param kind native kind
     */
    public record Registry(long handle, RegistryPhase phase, RegistryKind kind) implements Payload {}
}
