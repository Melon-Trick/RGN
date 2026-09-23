package fr.vriege.beyondthestar.navigation.coordination;

import fr.vriege.beyondthestar.geometry.Vec3;

/** A native schedule sample. Values are meaningful only on success.
 * @param status native sampling status
 * @param position reserved sphere center
 * @param velocity right-continuous segment velocity, zero at the final knot
 * @param nextSeconds next knot, or final time at the endpoint
 * @param radius reserved sphere radius including tracking tolerance */
public record ReservationSample(
        ReservationStatus status, Vec3 position, Vec3 velocity, double nextSeconds, float radius) {}
