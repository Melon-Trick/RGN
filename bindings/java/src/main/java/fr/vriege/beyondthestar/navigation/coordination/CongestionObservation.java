package fr.vriege.beyondthestar.navigation.coordination;

import fr.vriege.beyondthestar.geometry.Bounds3;

/** Pressure after decay at the captured clock.
 * @param id stable host observation identity
 * @param bounds observed region
 * @param pressure added cost per world unit
 * @param seconds last refresh time */
public record CongestionObservation(long id, Bounds3 bounds, float pressure, double seconds) {}
