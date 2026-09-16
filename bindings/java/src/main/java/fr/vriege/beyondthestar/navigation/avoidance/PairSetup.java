package fr.vriege.beyondthestar.navigation.avoidance;

/** Mutable callback configuration for {@link PairParameters}. */
public final class PairSetup {
    private float avoidanceWeight;
    private float repulsionWeight;
    private float cohesionWeight;
    private float repulsionDistance;
    private float cohesionDistance;
    private boolean ignore;

    PairSetup(PairParameters initial) {
        avoidanceWeight = initial.avoidanceWeight();
        repulsionWeight = initial.repulsionWeight();
        cohesionWeight = initial.cohesionWeight();
        repulsionDistance = initial.repulsionDistance();
        cohesionDistance = initial.cohesionDistance();
        ignore = initial.ignore();
    }
    /** Sets collision prediction weight.
     * @param value new value
     * @return this configuration
     */
    public PairSetup avoidanceWeight(float value) {
        avoidanceWeight = value;
        return this;
    }
    /** Sets separation weight.
     * @param value new value
     * @return this configuration
     */
    public PairSetup repulsionWeight(float value) {
        repulsionWeight = value;
        return this;
    }
    /** Sets attraction weight.
     * @param value new value
     * @return this configuration
     */
    public PairSetup cohesionWeight(float value) {
        cohesionWeight = value;
        return this;
    }
    /** Sets separation distance in world units.
     * @param value new value
     * @return this configuration
     */
    public PairSetup repulsionDistance(float value) {
        repulsionDistance = value;
        return this;
    }
    /** Sets cohesion distance in world units.
     * @param value new value
     * @return this configuration
     */
    public PairSetup cohesionDistance(float value) {
        cohesionDistance = value;
        return this;
    }
    /** Sets whether this directed pair ignores interaction costs.
     * @param value new value
     * @return this configuration
     */
    public PairSetup ignore(boolean value) {
        ignore = value;
        return this;
    }

    PairParameters snapshot() {
        return new PairParameters(
                avoidanceWeight, repulsionWeight, cohesionWeight, repulsionDistance, cohesionDistance, ignore);
    }
}
