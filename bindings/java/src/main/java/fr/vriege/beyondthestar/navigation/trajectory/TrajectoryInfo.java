package fr.vriege.beyondthestar.navigation.trajectory;

/**
 * Aggregate information for a fitted continuous trajectory.
 *
 * @param length total curve length in world units
 * @param segmentCount number of polynomial/native curve segments
 * @param sampleCount number of validation/lookup samples retained by the native trajectory
 * @param volumeRevision volume revision against which the curve was validated
 */
public record TrajectoryInfo(float length, long segmentCount, long sampleCount, long volumeRevision) {}
