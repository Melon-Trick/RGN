package fr.vriege.beyondthestar.runtime;

import java.util.Arrays;

/**
 * Stable status values returned by native ABI major 1.
 *
 * <p>Most non-success statuses are surfaced as {@link NativeException}. A few control-flow statuses
 * have idiomatic Java representations: for example an elapsed query wait returns {@code false} and
 * a cancellation that can no longer be accepted returns {@code false}. {@link #UNKNOWN} preserves
 * forward compatibility when a newer ABI minor introduces a status this artifact does not know.</p>
 */
public enum NativeStatus {
    /** Operation completed successfully. */
    SUCCESS(0),
    /** A pointer, structure, range, enum value or combination of arguments was invalid. */
    INVALID_ARGUMENT(1),
    /** Navigation data construction or reconstruction failed. */
    BUILD_FAILED(2),
    /** No route satisfying the request and partial-result policy exists. */
    NO_PATH(3),
    /** Native allocation could not be satisfied. */
    OUT_OF_MEMORY(4),
    /** An invariant or unexpected native failure was encountered. */
    INTERNAL_ERROR(5),
    /** An asynchronous result/state transition is not available yet. */
    NOT_READY(6),
    /** Work ended because cancellation was accepted. */
    CANCELLED(7),
    /** Work exceeded its scheduler/runtime deadline. */
    TIMED_OUT(8),
    /** A hard node, queue, memory or execution budget was exhausted. */
    BUDGET_EXCEEDED(9),
    /** The caller and library do not share a compatible ABI major/minor contract. */
    INCOMPATIBLE_ABI(10),
    /** The loaded native build or operation does not support the requested capability. */
    NOT_SUPPORTED(11),
    /** Forward-compatible representation of an unrecognized native integer. */
    UNKNOWN(-1);

    private final int nativeValue;

    NativeStatus(int nativeValue) {
        this.nativeValue = nativeValue;
    }

    /**
     * Returns the stable ABI integer for low-level telemetry or adapter code.
     *
     * @return native status integer; {@code -1} for {@link #UNKNOWN}
     */
    public int nativeValue() {
        return nativeValue;
    }

    /**
     * Maps a stable ABI integer without throwing on values added by a newer library.
     *
     * @param value native status integer
     * @return matching status, or {@link #UNKNOWN}
     */
    public static NativeStatus fromNative(int value) {
        return Arrays.stream(values())
                .filter(status -> status.nativeValue == value)
                .findFirst()
                .orElse(UNKNOWN);
    }
}
