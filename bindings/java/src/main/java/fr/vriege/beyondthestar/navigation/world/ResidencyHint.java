package fr.vriege.beyondthestar.navigation.world;

import java.util.Objects;
import java.util.function.Consumer;

/** Shared native residency values. Pins remain subject to budgets.
 * @param rebuildCostMs native rebuildCostMs
 * @param pinned native pinned */
public record ResidencyHint(float rebuildCostMs, boolean pinned) {
    /** Validates finite nonnegative values. */
    public ResidencyHint {
        if (!Float.isFinite(rebuildCostMs) || rebuildCostMs < 0)
            throw new IllegalArgumentException("invalid rebuildCostMs");
    }
    /** Default disabled policy.
     * @return defaults */
    public static ResidencyHint defaults() {
        return new ResidencyHint(0, false);
    }
    /** Configures values with fluent setters.
     * @param configure callback
     * @return validated values */
    public static ResidencyHint configure(Consumer<ResidencyHintSetup> configure) {
        var setup = new ResidencyHintSetup();
        Objects.requireNonNull(configure).accept(setup);
        return setup.settings();
    }
}
