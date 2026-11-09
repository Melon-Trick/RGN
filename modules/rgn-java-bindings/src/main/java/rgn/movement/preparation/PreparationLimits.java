// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.movement.preparation;

/** Public work and memory quotas for preparation; values are not silently increased. */
public record
    PreparationLimits(long work, long inputBytes, long movementChoices, long sequencePhases,
        long checkBytes, long sequenceScratchBytes, long sequenceBytes, long samplingBytes) {
    public PreparationLimits {
        if (work < 0 || inputBytes < 0 || movementChoices < 0 || sequencePhases < 0
            || checkBytes < 0 || sequenceScratchBytes < 0 || sequenceBytes < 0
            || samplingBytes < 0) {
            throw new IllegalArgumentException("Limits must be nonnegative");
        }
    }
}
