package fr.vriege.beyondthestar.navigation.coordination;

import java.util.List;

/** Independent coarse schedule, with goal dwell through the horizon.
 *
 * @param agent owner
 * @param arrivalSeconds final arrival
 * @param points timed spherical occupancy
 * @param steps scheduled graph portals and waits */
public record MapfRoute(long agent, double arrivalSeconds, List<TimedPoint> points, List<MapfStep> steps) {
    /** Validates and retains the supplied record components. */
    public MapfRoute {
        points = List.copyOf(points);
        steps = List.copyOf(steps);
    }
}
