package fr.vriege.beyondthestar.navigation.tactical;

import fr.vriege.beyondthestar.geometry.Vec3;
import java.util.List;

/** Callback-local fluent tactical configuration. */
public final class TacticalQuerySetup {
    private Vec3 origin;
    private List<Vec3> observers;
    private VisibilityPreference visibility;
    private float distanceWeight;
    private float visibilityWeight;
    private float spaceWeight;
    private long maximumResults;
    /** Initializes native defaults. */
    public TacticalQuerySetup() {
        var defaults = TacticalQuery.defaults();
        origin = defaults.origin();
        observers = defaults.observers();
        visibility = defaults.visibility();
        distanceWeight = defaults.distanceWeight();
        visibilityWeight = defaults.visibilityWeight();
        spaceWeight = defaults.spaceWeight();
        maximumResults = defaults.maximumResults();
    }
    /** Sets origin.
     * @param value native parameter
     * @return this setup */
    public TacticalQuerySetup origin(Vec3 value) {
        origin = value;
        return this;
    }
    /** Sets observers.
     * @param value native parameter
     * @return this setup */
    public TacticalQuerySetup observers(List<Vec3> value) {
        observers = value;
        return this;
    }
    /** Sets visibility.
     * @param value native parameter
     * @return this setup */
    public TacticalQuerySetup visibility(VisibilityPreference value) {
        visibility = value;
        return this;
    }
    /** Sets distanceWeight.
     * @param value native parameter
     * @return this setup */
    public TacticalQuerySetup distanceWeight(float value) {
        distanceWeight = value;
        return this;
    }
    /** Sets visibilityWeight.
     * @param value native parameter
     * @return this setup */
    public TacticalQuerySetup visibilityWeight(float value) {
        visibilityWeight = value;
        return this;
    }
    /** Sets spaceWeight.
     * @param value native parameter
     * @return this setup */
    public TacticalQuerySetup spaceWeight(float value) {
        spaceWeight = value;
        return this;
    }
    /** Sets maximumResults.
     * @param value native parameter
     * @return this setup */
    public TacticalQuerySetup maximumResults(long value) {
        maximumResults = value;
        return this;
    }
    /** Captures the settings.
     * @return immutable settings */
    public TacticalQuery settings() {
        return new TacticalQuery(
                origin, observers, visibility, distanceWeight, visibilityWeight, spaceWeight, maximumResults);
    }
}
