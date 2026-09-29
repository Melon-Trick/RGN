package fr.vriege.beyondthestar.navigation.world;

import fr.vriege.beyondthestar.runtime.NativeStatus;

/** Admission result for one backend and algorithm pair, using native creation checks.
 * @param backend requested backend
 * @param algorithm requested field strategy
 * @param status SUCCESS or NOT_SUPPORTED
 * @param hardware true for a real hardware GPU
 * @param binary64Costs exact binary64 cost arithmetic
 * @param timestamps device timestamps available
 * @param maximumStorageBytes maximum device storage buffer range, zero for CPU
 * @param device admitted device name
 * @param message reason for an unsupported pair */
public record ComputeCapabilities(
        ComputeBackend backend,
        IncrementalAlgorithm algorithm,
        NativeStatus status,
        boolean hardware,
        boolean binary64Costs,
        boolean timestamps,
        long maximumStorageBytes,
        String device,
        String message) {}
