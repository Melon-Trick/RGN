package fr.vriege.beyondthestar.navigation.trajectory;

/**
 * Metadata for a captured provider route or provider-local leaf.
 * @param status composite route, certification or explicit discrete-fallback reason
 * @param curve curve metadata, all zero when no curve was certified
 */
public record MotionPlanInfo(MotionPlanStatus status, TrajectoryInfo curve) {}
