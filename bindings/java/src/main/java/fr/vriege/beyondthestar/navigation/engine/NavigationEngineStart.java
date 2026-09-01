package fr.vriege.beyondthestar.navigation.engine;

import fr.vriege.beyondthestar.runtime.NativeStatus;
import java.util.Objects;

/**
 * Metadata for an accepted navigation request.
 *
 * @param requestId nonzero engine-local request identifier
 * @param pathStatus initial native path result
 */
public record NavigationEngineStart(long requestId, NativeStatus pathStatus) {
    /** Validates required request metadata. */
    public NavigationEngineStart {
        Objects.requireNonNull(pathStatus, "pathStatus");
        if (requestId == 0) {
            throw new IllegalArgumentException("requestId cannot be zero");
        }
    }
}
