package fr.vriege.rgn.navigation.models;

import java.util.Objects;
import java.util.Optional;

/**
 * Result and producer facts captured by the same native call. Existing result types
 * remain unchanged. An empty receipt means no applicable final proposal, including
 * a raw driven body hidden by Engine publication gates. Refusals retain their typed
 * result and work accounting. Native/API errors still throw without returning a result.
 * @param <T> existing controller, reserved-controller or Engine result type
 * @param result original result under its existing ownership and admission contract
 * @param receipt optional facts; neither presence nor absence grants physical authority
 */
public record DrivenStepResult<T>(T result, Optional<DrivenStepReceipt> receipt) {
    /** Requires the original result and an explicit optional receipt. */
    public DrivenStepResult {
        Objects.requireNonNull(result, "result");
        Objects.requireNonNull(receipt, "receipt");
    }
}
