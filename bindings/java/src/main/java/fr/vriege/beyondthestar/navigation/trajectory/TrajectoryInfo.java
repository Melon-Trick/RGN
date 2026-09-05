package fr.vriege.beyondthestar.navigation.trajectory;

/**
 * Aggregate information for a fitted continuous trajectory.
 *
 * @param length total curve length in world units
 * @param segmentCount number of polynomial/native curve segments
 * @param sampleCount number of validation/lookup samples retained by the native trajectory
 * @param volumeRevision native constraint revision: the Volume revision for volumetric trajectories,
 *                       or the Ground surface-policy stamp for captured Ground plans; not a world revision
 */
public record TrajectoryInfo(float length, long segmentCount, long sampleCount, long volumeRevision) {}
