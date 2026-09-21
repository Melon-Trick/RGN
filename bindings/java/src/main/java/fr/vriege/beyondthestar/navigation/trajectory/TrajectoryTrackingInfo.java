package fr.vriege.beyondthestar.navigation.trajectory;
/** Last native tracking decision and projection. A stale/invalid observation retains the preceding projection.
 * @param status maintenance decision
 * @param projectedDistance discrete closest sample's arc distance
 * @param deviation distance from observation to that sample; may be infinite if no sample was usable
 */
public record TrajectoryTrackingInfo(TrajectoryTrackingStatus status, float projectedDistance, float deviation) {}
