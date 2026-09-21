package fr.vriege.beyondthestar.navigation.world;

import fr.vriege.beyondthestar.geometry.Bounds3;
import java.util.Objects;
import java.util.function.Consumer;

/** Immutable area metadata, resolved by priority then smallest identity.
 * @param id zero for insertion, native identity for update
 * @param bounds provider-frame region
 * @param semantic built-in description
 * @param action host action identifier; metadata only, no link is created
 * @param traversalCostMultiplier cost factor, at least one
 * @param priority larger wins
 * @param blocked default admission refusal
 * @param userData opaque host data */
public record SemanticArea(
        long id,
        Bounds3 bounds,
        SemanticKind semantic,
        long action,
        float traversalCostMultiplier,
        int priority,
        boolean blocked,
        long userData) {
    /** Validates area references and the finite native cost factor. */
    public SemanticArea {
        Objects.requireNonNull(bounds, "bounds");
        Objects.requireNonNull(semantic, "semantic");
        if (!Float.isFinite(traversalCostMultiplier) || traversalCostMultiplier < 1)
            throw new IllegalArgumentException("semantic cost must be finite and at least one");
    }
    /** Configures an area without a terminal builder call.
     * @param bounds provider-frame bounds
     * @param configure setup
     * @return immutable area */
    public static SemanticArea at(Bounds3 bounds, Consumer<SemanticAreaSetup> configure) {
        var setup = new SemanticAreaSetup(bounds);
        configure.accept(setup);
        return setup.value();
    }
}
