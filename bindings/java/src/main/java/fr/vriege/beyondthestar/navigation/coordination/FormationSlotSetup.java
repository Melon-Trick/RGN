package fr.vriege.beyondthestar.navigation.coordination;

import fr.vriege.beyondthestar.geometry.Vec3;

/**
 * Fluent input without a terminal build method.
 */
public final class FormationSlotSetup {
    private long id = 0;
    private Vec3 position = Vec3.ZERO;
    private float clearance = 0;
    /**
     * Creates editable settings.
     */
    public FormationSlotSetup() {}
    /**
     * Sets the nonzero, caller-owned identity.
     *
     * @param value id
     * @return this setup
     */
    public FormationSlotSetup id(long value) {
        id = value;
        return this;
    }
    /**
     * Sets the world-space position.
     *
     * @param value position
     * @return this setup
     */
    public FormationSlotSetup position(Vec3 value) {
        position = value;
        return this;
    }
    /**
     * Sets the largest spherical body radius admitted by this target.
     *
     * @param value clearance
     * @return this setup
     */
    public FormationSlotSetup clearance(float value) {
        clearance = value;
        return this;
    }

    FormationSlot settings() {
        return new FormationSlot(id, position, clearance);
    }
}
