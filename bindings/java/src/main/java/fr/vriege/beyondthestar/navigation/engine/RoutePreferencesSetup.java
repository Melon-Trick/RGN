package fr.vriege.beyondthestar.navigation.engine;

import fr.vriege.beyondthestar.navigation.trajectory.RoutePreferences;

/** Callback-local route preferences, validated by the owning call. */
public final class RoutePreferencesSetup {
    private float extraClearance;
    private float clearanceWeight;
    private float slopeWeight;
    private float actionWeight;

    RoutePreferencesSetup(RoutePreferences value) {
        extraClearance = value.extraClearance();
        clearanceWeight = value.clearanceWeight();
        slopeWeight = value.slopeWeight();
        actionWeight = value.actionWeight();
    }
    /** Sets extraClearance.
     * @param value preference
     * @return this configuration
     */
    public RoutePreferencesSetup extraClearance(float value) {
        extraClearance = value;
        return this;
    }
    /** Sets clearanceWeight.
     * @param value preference
     * @return this configuration
     */
    public RoutePreferencesSetup clearanceWeight(float value) {
        clearanceWeight = value;
        return this;
    }
    /** Sets slopeWeight.
     * @param value preference
     * @return this configuration
     */
    public RoutePreferencesSetup slopeWeight(float value) {
        slopeWeight = value;
        return this;
    }
    /** Sets actionWeight.
     * @param value preference
     * @return this configuration
     */
    public RoutePreferencesSetup actionWeight(float value) {
        actionWeight = value;
        return this;
    }

    RoutePreferences snapshot() {
        return new RoutePreferences(extraClearance, clearanceWeight, slopeWeight, actionWeight);
    }
}
