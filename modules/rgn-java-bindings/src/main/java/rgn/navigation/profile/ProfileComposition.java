// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.navigation.profile;

import java.util.Objects;
import rgn.navigation.configuration.MovementRequest;
import rgn.navigation.profile.NavigationProfile.SetupLimits;
import rgn.support.Revision;
import rgn.support.Status;

/** Settings/diagnostics of the native profile constructor, not a second resolver. */
public final class ProfileComposition {
    private ProfileComposition() {}
    public record Revisions(Revision common, Revision profile, Revision effective) {
        public Revisions {
            Objects.requireNonNull(common);
            Objects.requireNonNull(profile);
            Objects.requireNonNull(effective);
        }
    }
    public record
        CaptureLimits(long maximumKeyBytes, long maximumPasses, long maximumWeights,
                      long maximumMovementItems, long maximumDurations, long maximumBytes) {
        public CaptureLimits {
            nonnegative(maximumKeyBytes, maximumPasses, maximumWeights, maximumMovementItems,
                        maximumDurations, maximumBytes);
        }
    }
    public record StagingLimits(long maximumKeyBytes, long maximumPasses, long maximumBytes,
                                long maximumFollowingWeights) {
        public StagingLimits(long maximumKeyBytes, long maximumPasses, long maximumBytes) {
            this(maximumKeyBytes, maximumPasses, maximumBytes, 0);
        }
        public StagingLimits {
            nonnegative(maximumKeyBytes, maximumPasses, maximumBytes, maximumFollowingWeights);
        }
    }
    /** Native grants and Java wire have separate, explicit bounds; VM overhead is excluded. */
    public record
        Settings(Revisions revisions, SetupLimits setup, CaptureLimits capture,
                 StagingLimits staging, long maximumStrategyKeyBytes, long maximumWireBytes,
                 long maximumFollowingCandidates, long maximumFollowingBytes) {
        public Settings {
            Objects.requireNonNull(revisions);
            Objects.requireNonNull(setup);
            Objects.requireNonNull(capture);
            Objects.requireNonNull(staging);
            nonnegative(maximumStrategyKeyBytes, maximumWireBytes, maximumFollowingCandidates,
                        maximumFollowingBytes);
        }
    }
    public record CaptureStatistics(long work, long keyBytes, long passes, long weights,
                                    long movementItems, long durations, long residentBytes,
                                    long peakBytes, long quotaControlBytes,
                                    long captureControlBytes) {
        public CaptureStatistics(long work, long keyBytes, long passes, long weights,
                                 long movementItems, long durations, long residentBytes,
                                 long peakBytes, long quotaControlBytes) {
            this(work, keyBytes, passes, weights, movementItems, durations, residentBytes,
                 peakBytes, quotaControlBytes, 0);
        }
    }
    public record StagingStatistics(long work, long keyBytes, long passes, long residentBytes,
                                    long peakBytes, long quotaControlBytes, long followingWeights) {
    }
    public record TableStatistics(long movementResidentBytes, long movementPeakBytes,
                                  long followingResidentBytes, long followingPeakBytes) {}
    /** Phase counters, not RSS or live capture residency after return. */
    public record Report(Status status, MovementRequest.Issue movementIssue, long work,
                         long wireBytes, long conversionPeakBytes, CaptureStatistics capture,
                         StagingStatistics staging, TableStatistics tables) {}
    private static void nonnegative(long... values) {
        for (long value : values)
            if (value < 0)
                throw new IllegalArgumentException("Composition limits must be nonnegative");
    }
}
