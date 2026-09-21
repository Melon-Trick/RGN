package fr.vriege.beyondthestar.navigation.world;

import fr.vriege.beyondthestar.geometry.Vec3;

/** Fluent native RaycastQuery configuration. */
public final class RaycastSetup {
    private Vec3 start;
    private Vec3 end;
    private float radius;
    private boolean collectTraversal;

    RaycastSetup(Vec3 start, Vec3 end) {
        var defaults = RaycastQuery.between(start, end);
        this.start = defaults.start();
        this.end = defaults.end();
        radius = defaults.radius();
        collectTraversal = defaults.collectTraversal();
    }
    /** Sets start.
     * @param value native value
     * @return this setup */
    public RaycastSetup start(Vec3 value) {
        start = value;
        return this;
    }
    /** Sets end.
     * @param value native value
     * @return this setup */
    public RaycastSetup end(Vec3 value) {
        end = value;
        return this;
    }
    /** Sets radius.
     * @param value native value
     * @return this setup */
    public RaycastSetup radius(float value) {
        radius = value;
        return this;
    }
    /** Sets collectTraversal.
     * @param value native value
     * @return this setup */
    public RaycastSetup collectTraversal(boolean value) {
        collectTraversal = value;
        return this;
    }

    RaycastQuery settings() {
        return new RaycastQuery(start, end, radius, collectTraversal);
    }
}
