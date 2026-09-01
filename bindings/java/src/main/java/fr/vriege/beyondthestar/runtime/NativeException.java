package fr.vriege.beyondthestar.runtime;

/**
 * Reports a failed checked native operation as an idiomatic Java exception.
 *
 * <p>The message is copied immediately from the native thread-local error buffer, so it remains
 * valid after later native calls. The stable {@link #status()} should drive program behavior;
 * messages are human-oriented diagnostics and may become more specific across native versions.</p>
 */
public final class NativeException extends RuntimeException {
    private static final long serialVersionUID = 1L;

    /** Machine-readable stable category copied from the native status code. */
    private final NativeStatus status;

    /**
     * Creates an exception from a stable status and already copied diagnostic.
     *
     * <p>Application code normally receives instances from the SDK rather than constructing them.
     * The constructor is public for framework adapters that preserve errors across an additional
     * language or process boundary.</p>
     *
     * @param status stable failure category
     * @param message human-readable native diagnostic
     */
    public NativeException(NativeStatus status, String message) {
        super(message);
        this.status = status;
    }

    /**
     * Returns the machine-readable stable failure category.
     *
     * @return native status corresponding to this exception
     */
    public NativeStatus status() {
        return status;
    }
}
