package fr.vriege.beyondthestar.navigation.trajectory;

import fr.vriege.beyondthestar.geometry.Vec3;

/** Optional soft-clearance strategy; ordinary constraints use the native bounded probe default. */
public interface TrajectoryRoomPreference extends TrajectoryConstraint {
    /** Scores additional room, never a collision certificate.
     * @param point position
     * @param radius body radius
     * @param horizon maximum desired extra clearance
     * @return finite score between zero and horizon */
    float preferredRoom(Vec3 point, float radius, float horizon);
}
