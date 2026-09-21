package fr.vriege.beyondthestar.navigation.world;

import fr.vriege.beyondthestar.geometry.Bounds3;

/** Mutable area setup consumed synchronously by SemanticArea.at. */
public final class SemanticAreaSetup {
    private long id = 0;
    private Bounds3 bounds;
    private SemanticKind semantic = SemanticKind.NONE;
    private long action = 0;
    private float traversalCostMultiplier = 1;
    private int priority = 0;
    private boolean blocked = false;
    private long userData = 0;

    SemanticAreaSetup(Bounds3 bounds) {
        this.bounds = bounds;
    }
    /** Sets id.
     * @param value id
     * @return this setup */
    public SemanticAreaSetup id(long value) {
        id = value;
        return this;
    }
    /** Sets bounds.
     * @param value bounds
     * @return this setup */
    public SemanticAreaSetup bounds(Bounds3 value) {
        bounds = value;
        return this;
    }
    /** Sets semantic.
     * @param value semantic
     * @return this setup */
    public SemanticAreaSetup semantic(SemanticKind value) {
        semantic = value;
        return this;
    }
    /** Sets action.
     * @param value action
     * @return this setup */
    public SemanticAreaSetup action(long value) {
        action = value;
        return this;
    }
    /** Sets traversalCostMultiplier.
     * @param value traversalCostMultiplier
     * @return this setup */
    public SemanticAreaSetup traversalCostMultiplier(float value) {
        traversalCostMultiplier = value;
        return this;
    }
    /** Sets priority.
     * @param value priority
     * @return this setup */
    public SemanticAreaSetup priority(int value) {
        priority = value;
        return this;
    }
    /** Sets blocked.
     * @param value blocked
     * @return this setup */
    public SemanticAreaSetup blocked(boolean value) {
        blocked = value;
        return this;
    }
    /** Sets userData.
     * @param value userData
     * @return this setup */
    public SemanticAreaSetup userData(long value) {
        userData = value;
        return this;
    }

    SemanticArea value() {
        return new SemanticArea(id, bounds, semantic, action, traversalCostMultiplier, priority, blocked, userData);
    }
}
