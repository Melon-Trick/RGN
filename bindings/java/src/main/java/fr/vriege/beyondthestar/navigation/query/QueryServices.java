package fr.vriege.beyondthestar.navigation.query;

import fr.vriege.beyondthestar.geometry.VoxelCoordinate;
import java.util.Set;

/** Borrowed policy and telemetry services for host search implementations. */
public interface QueryServices {
    /** Returns the attached services for this query.
     * @return immutable feature set */
    Set<QueryFeature> availableFeatures();
    /** Invokes the attached spatial policy, or preserves the supplied default for an absent operation.
     *
     * @param context spatial input
     * @return validated policy value */
    float evaluate(QueryPolicyContext context);
    /** Invokes a legacy voxel policy through the retained snapshot.
     *
     * @param operation policy operation
     * @param from origin voxel
     * @param to target voxel
     *
     * @param defaultValue value used when no callback implements this operation
     * @return validated value */
    float evaluateVoxel(VoxelPolicyOperation operation, VoxelCoordinate from, VoxelCoordinate to, float defaultValue);
    /** Reports an expansion to the attached observer, if any.
     *
     * @param coordinate expanded voxel
     * @param accumulatedCost finite nonnegative cost */
    void expanded(VoxelCoordinate coordinate, float accumulatedCost);
}
