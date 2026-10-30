package fr.vriege.rgn.navigation.movement;

import fr.vriege.rgn.navigation.trajectory.TrajectorySegmentStatus;
import java.util.Optional;

/** Native atomic preparation diagnostic.
 * @param status exact outcome
 * @param selectedMode winning explicitly authorized mode, only on success
 * @param refusal typed oracle refusal, when that cause stopped preparation
 * @param attempts modes actually attempted
 * @param physicalSteps cumulative command attempts including invalid/throwing commands
 * @param segmentQueries observed swept-query calls across trials
 * @param forecastSteps physical steps in the selected forecast
 * @param pointCount owned forecast points
 * @param terminal terminal state, meaningful on success
 */
public record MovementPreparationInfo(
        MovementPreparationStatus status,
        Optional<MovementPredictionMode> selectedMode,
        Optional<TrajectorySegmentStatus> refusal,
        long attempts,
        long physicalSteps,
        long segmentQueries,
        long forecastSteps,
        long pointCount,
        MovementState terminal) {}
