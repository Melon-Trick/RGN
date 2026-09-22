package fr.vriege.beyondthestar.navigation.coordination;

import fr.vriege.beyondthestar.geometry.Vec3;
import java.util.Objects;
import java.util.function.Consumer;

/**
 * Immutable native formation input.
 * @param id id
 * @param position position
 * @param clearance clearance
 */
public record FormationSlot(long id, Vec3 position, float clearance) {
    /** Validates and retains the supplied record components. */
    public FormationSlot {
        Objects.requireNonNull(position);
        if (id == 0 || !Float.isFinite(clearance) || clearance < 0)
            throw new IllegalArgumentException("invalid formation slot");
    }
    /**
     * Creates an immutable configuration through fluent input.
     *
     * @param configure fluent input
     * @return immutable input
     */
    public static FormationSlot configure(Consumer<FormationSlotSetup> configure) {
        var setup = new FormationSlotSetup();
        Objects.requireNonNull(configure).accept(setup);
        return setup.settings();
    }
}
