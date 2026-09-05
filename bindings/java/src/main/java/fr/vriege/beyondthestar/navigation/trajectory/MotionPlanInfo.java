package fr.vriege.beyondthestar.navigation.trajectory;

/**
 * Execution-plan metadata for the currently captured provider segment.
 * @param status certification or explicit discrete-fallback reason
 * @param curve curve metadata, all zero when no curve was certified
 */
public record MotionPlanInfo(MotionPlanStatus status, TrajectoryInfo curve) {}
