package fr.vriege.beyondthestar.navigation.world;

import fr.vriege.beyondthestar.geometry.Vec3;

/** Fluent native ConeCastQuery configuration. */
public final class ConeCastSetup {
    private Vec3 origin;
    private Vec3 direction;
    private float length;
    private float halfAngleRadians;
    private long maximumResults;

    ConeCastSetup() {
        var defaults = ConeCastQuery.defaults();
        origin = defaults.origin();
        direction = defaults.direction();
        length = defaults.length();
        halfAngleRadians = defaults.halfAngleRadians();
        maximumResults = defaults.maximumResults();
    }
    /** Sets origin.
     * @param value native value
     * @return this setup */
    public ConeCastSetup origin(Vec3 value) {
        origin = value;
        return this;
    }
    /** Sets direction.
     * @param value native value
     * @return this setup */
    public ConeCastSetup direction(Vec3 value) {
        direction = value;
        return this;
    }
    /** Sets length.
     * @param value native value
     * @return this setup */
    public ConeCastSetup length(float value) {
        length = value;
        return this;
    }
    /** Sets halfAngleRadians.
     * @param value native value
     * @return this setup */
    public ConeCastSetup halfAngleRadians(float value) {
        halfAngleRadians = value;
        return this;
    }
    /** Sets maximumResults.
     * @param value native value
     * @return this setup */
    public ConeCastSetup maximumResults(long value) {
        maximumResults = value;
        return this;
    }

    ConeCastQuery settings() {
        return new ConeCastQuery(origin, direction, length, halfAngleRadians, maximumResults);
    }
}
